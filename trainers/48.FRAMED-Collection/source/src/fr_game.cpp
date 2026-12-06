#include "fr_game.h"

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "MinHook.h"

extern "C" {
float g_frEffectiveSpeed = 1.0f;
void* g_frOrigPanelLayoutUpdate = nullptr;
void* g_frOrigSchedulerUpdate = nullptr;
}

namespace fr {

TrainerState g_state;
uintptr_t g_exeBase = 0;

namespace {

CRITICAL_SECTION g_lock;
bool g_lockInit = false;
bool g_mhInit = false;
TelemetrySnapshot g_snapshot;
const uint8_t kZeroPanels[64] = {0};

using PFN_Void = void(__cdecl*)();
using PFN_ThisVoid = void(__thiscall*)(void* thisPtr);
using PFN_ThisInt = void(__thiscall*)(void* thisPtr, int arg);
using PFN_ThisByte = void(__thiscall*)(void* thisPtr, uint8_t arg);
using PFN_StdInt = void(__stdcall*)(int arg);
using PFN_StopPlay = void(__thiscall*)(void* pl, int a, int b, int c);
using PFN_MarkFail = void(__cdecl*)(int panelId, void* pl);
using PFN_GetPanelTable = const uint8_t*(__fastcall*)(int sceneId, int unusedEdx);
using PFN_IsSpecialLocked = uint8_t(__fastcall*)(int sceneId, int panelId);
using PFN_GetPanelCount = int(__fastcall*)(int sceneId, int unusedEdx);
using PFN_SetUnlocked = void(__thiscall*)(void* sv, int maxLevel, uint8_t completed);

using PFN_SDL_GL_SwapWindow = void(__cdecl*)(void* window);
using PFN_SDL_PollEvent = int(__cdecl*)(void* eventPtr);

PFN_Void g_origGmUpdate = nullptr;
PFN_StopPlay g_origStopPlay = nullptr;
PFN_MarkFail g_origMarkFail = nullptr;
PFN_GetPanelTable g_origGetLockedPanels = nullptr;
PFN_GetPanelTable g_origGetUnmovablePanels = nullptr;
PFN_IsSpecialLocked g_origIsPanelSpecialLocked = nullptr;
PFN_IsSpecialLocked g_origIsPanelImmovable = nullptr;
PFN_SDL_GL_SwapWindow g_origSdlSwap = nullptr;
PFN_SDL_PollEvent g_origSdlPollEvent = nullptr;

// Helper pointers (called directly, not hooked)
PFN_ThisVoid FnSaveProgress = nullptr;
PFN_ThisInt FnOnLevelComplete = nullptr;
PFN_StdInt FnOnLevelSelected = nullptr;
PFN_ThisByte FnSetFastForward = nullptr;
PFN_SetUnlocked FnScrollViewSetUnlocked = nullptr;
PFN_GetPanelCount FnGetPanelCount = nullptr;
PFN_MarkFail FnPanelSuccess = nullptr;
PFN_ThisVoid FnPlayNextPanel = nullptr;

bool IsReadablePtr(uintptr_t addr, size_t size = 4) {
    if (addr < 0x10000u) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQuery(reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) != sizeof(mbi)) {
        return false;
    }
    if (mbi.State != MEM_COMMIT) return false;
    constexpr DWORD kBadProtect = PAGE_NOACCESS | PAGE_GUARD;
    if (mbi.Protect & kBadProtect) return false;
    uintptr_t regionEnd = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    return (addr + size) <= regionEnd;
}

template <typename T>
T ReadMem(uintptr_t addr, T fallback = T{}) {
    if (!IsReadablePtr(addr, sizeof(T))) return fallback;
    T val{};
    std::memcpy(&val, reinterpret_cast<const void*>(addr), sizeof(T));
    return val;
}

template <typename T>
void WriteMem(uintptr_t addr, T val) {
    if (!IsReadablePtr(addr, sizeof(T))) return;
    std::memcpy(reinterpret_cast<void*>(addr), &val, sizeof(T));
}

bool GetIniPath(wchar_t* outBuf, size_t count) {
    DWORD n = GetModuleFileNameW(nullptr, outBuf, static_cast<DWORD>(count));
    if (n == 0 || n >= count) return false;
    wchar_t* slash = wcsrchr(outBuf, L'\\');
    if (!slash) return false;
    slash[1] = L'\0';
    wcscat_s(outBuf, count, L"FramedTrainer.ini");
    return true;
}

bool GetLogPath(wchar_t* outBuf, size_t count) {
    DWORD n = GetModuleFileNameW(nullptr, outBuf, static_cast<DWORD>(count));
    if (n == 0 || n >= count) return false;
    wchar_t* slash = wcsrchr(outBuf, L'\\');
    if (!slash) return false;
    slash[1] = L'\0';
    wcscat_s(outBuf, count, L"FramedTrainer.log");
    return true;
}

const int* GetSceneTable(int activeGame, int& outCount) {
    if (activeGame == 1) {
        outCount = 46;
        return reinterpret_cast<const int*>(Va(kVaTableFramed2));
    }
    outCount = 47;
    return reinterpret_cast<const int*>(Va(kVaTableFramed1));
}

int FindSceneIndex(const int* table, int count, int sceneId) {
    for (int i = 0; i < count; ++i) {
        if (table[i] == sceneId) return i;
    }
    return -1;
}

void ApplyUnlockAllToGm(uintptr_t gm, bool callSave) {
    int activeGame = ReadMem<int>(gm + 0x54C, 0);
    int tableCount = 0;
    const int* table = GetSceneTable(activeGame, tableCount);
    // table[0] = -1 (Title), table[count-1] = -2 (Credits), table[count-2] = final playable scene
    int lastPlayable = (tableCount >= 3) ? table[tableCount - 2] : 9008;

    WriteMem<int>(gm + 0x04, lastPlayable);
    WriteMem<uint8_t>(gm + 0x08, 1);
    for (int i = 0; i < 8; ++i) {
        WriteMem<uint8_t>(gm + 0x09 + i, 1);
    }
    WriteMem<uint8_t>(gm + 0x18, 1);

    uintptr_t levelMenu = ReadMem<uintptr_t>(gm + 0x57C, 0);
    if (levelMenu && FnScrollViewSetUnlocked) {
        uintptr_t scrollView = ReadMem<uintptr_t>(levelMenu + 0x228, 0);
        if (IsReadablePtr(scrollView, 0x220)) {
            FnScrollViewSetUnlocked(reinterpret_cast<void*>(scrollView), lastPlayable, 1);
        }
    }
    if (callSave && FnSaveProgress) {
        FnSaveProgress(reinterpret_cast<void*>(gm));
    }
}

void RefreshTelemetryAndApplyRuntime(uintptr_t gm) {
    TelemetrySnapshot snap;
    snap.hooksReady = g_mhInit;
    snap.binaryMatched = g_snapshot.binaryMatched;
    snap.virtW = ReadMem<int>(Va(kVaVirtualWidth), 1280);
    snap.virtH = ReadMem<int>(Va(kVaVirtualHeight), 720);
    if (snap.virtW <= 0) snap.virtW = 1280;
    if (snap.virtH <= 0) snap.virtH = 720;

    if (IsReadablePtr(gm, 0x590)) {
        snap.gmValid = true;
        snap.highestUnlocked = ReadMem<int>(gm + 0x04, 0);
        snap.gameCompleted = ReadMem<uint8_t>(gm + 0x08, 0) != 0;
        snap.gameState = ReadMem<int>(gm + 0x540, 0);
        snap.activeGame = ReadMem<int>(gm + 0x54C, 0);
        snap.sceneId = ReadMem<int>(gm + 0x550, 0);
        snap.fastForward = ReadMem<uint8_t>(gm + 0x55E, 0) != 0;

        int tableCount = 0;
        const int* table = GetSceneTable(snap.activeGame, tableCount);
        snap.sceneTotal = (tableCount >= 2) ? (tableCount - 2) : 0;
        snap.sceneIdx = FindSceneIndex(table, tableCount, snap.sceneId);

        bool inPlay = (snap.gameState == 4);
        g_frEffectiveSpeed = inPlay ? g_state.CurrentSpeed() : 1.0f;

        if (g_state.unlockAll.load() && (!snap.gameCompleted || g_state.queuedApplyUnlock.exchange(0) != 0)) {
            ApplyUnlockAllToGm(gm, true);
            snap.highestUnlocked = ReadMem<int>(gm + 0x04, 0);
            snap.gameCompleted = ReadMem<uint8_t>(gm + 0x08, 0) != 0;
        } else if (g_state.queuedApplyUnlock.exchange(0) != 0 && g_state.unlockAll.load()) {
            ApplyUnlockAllToGm(gm, true);
        }

        uintptr_t pl = ReadMem<uintptr_t>(gm + 0x574, 0);
        if (inPlay && IsReadablePtr(pl, 0x200)) {
            snap.plValid = true;
            if (g_state.godMode.load()) {
                WriteMem<uint8_t>(pl + 0x20, 0);
            }
            if (g_state.freeEdit.load()) {
                WriteMem<uint8_t>(pl + 0x1DD, 0);
            }
            snap.playIndex = ReadMem<int>(pl + 0x18, -1);
            snap.didFail = ReadMem<uint8_t>(pl + 0x20, 0) != 0;

            uintptr_t vecBeg = ReadMem<uintptr_t>(pl + 0x08, 0);
            uintptr_t vecEnd = ReadMem<uintptr_t>(pl + 0x0C, 0);
            if (vecEnd >= vecBeg && (vecEnd - vecBeg) <= 4u * 64u && IsReadablePtr(vecBeg, vecEnd - vecBeg)) {
                size_t count = (vecEnd - vecBeg) / 4u;
                const uint8_t* lockedArr = (g_origGetLockedPanels && snap.sceneId > 0)
                    ? g_origGetLockedPanels(snap.sceneId, 0) : nullptr;
                const uint8_t* unmovableArr = (g_origGetUnmovablePanels && snap.sceneId > 0)
                    ? g_origGetUnmovablePanels(snap.sceneId, 0) : nullptr;
                int totalScenePanels = (FnGetPanelCount && snap.sceneId > 0)
                    ? FnGetPanelCount(snap.sceneId, 0) : 0;

                snap.panels.reserve(count);
                for (size_t i = 0; i < count; ++i) {
                    uintptr_t p = ReadMem<uintptr_t>(vecBeg + i * 4u, 0);
                    if (!IsReadablePtr(p, 0x2120)) continue;

                    if (g_state.unlockPanels.load() || g_state.freeEdit.load()) {
                        WriteMem<uint8_t>(p + 0x2111, 1);
                        if (g_state.freeEdit.load() || snap.playIndex < 0) {
                            WriteMem<uint8_t>(p + 0x2113, 0);
                        }
                    }

                    PanelInfo info;
                    info.id = ReadMem<int>(p + 0x00, 0);
                    info.x = ReadMem<float>(p + 0x1F7C, 0.0f);
                    info.y = ReadMem<float>(p + 0x1F80, 0.0f);
                    info.w = ReadMem<float>(p + 0x1F94, 0.0f);
                    info.h = ReadMem<float>(p + 0x1F98, 0.0f);
                    info.interactable = ReadMem<uint8_t>(p + 0x2111, 0);
                    info.runtimeLocked = ReadMem<uint8_t>(p + 0x2113, 0);

                    if (info.id >= 1 && info.id <= totalScenePanels) {
                        if (lockedArr && lockedArr[info.id - 1] != 0) info.staticLocked = true;
                        if (unmovableArr && unmovableArr[info.id - 1] != 0) info.staticFixed = true;
                    }
                    if (!info.staticLocked && g_origIsPanelSpecialLocked && snap.sceneId > 0) {
                        if (g_origIsPanelSpecialLocked(snap.sceneId, info.id) != 0) info.staticLocked = true;
                    }
                    if (!info.staticFixed && g_origIsPanelImmovable && snap.sceneId > 0) {
                        if (g_origIsPanelImmovable(snap.sceneId, info.id) != 0) info.staticFixed = true;
                    }
                    snap.panels.push_back(info);
                }
            }
        }

        // Execute queued main-thread gameplay commands
        if (g_state.queuedToggleFF.exchange(0) != 0 && FnSetFastForward) {
            uint8_t nextFf = snap.fastForward ? 0 : 1;
            FnSetFastForward(reinterpret_cast<void*>(gm), nextFf);
        }

        if (g_state.queuedSolve.exchange(0) != 0 && inPlay && snap.sceneId > 0 && FnOnLevelComplete) {
            if (IsReadablePtr(pl, 0x24)) {
                WriteMem<uint8_t>(pl + 0x20, 0);
            }
            FnOnLevelComplete(reinterpret_cast<void*>(gm), snap.sceneId);
        }

        uintptr_t levelMenu = ReadMem<uintptr_t>(gm + 0x57C, 0);
        int delta = g_state.queuedLevelDelta.exchange(0);
        if (delta != 0 && FnOnLevelSelected && IsReadablePtr(levelMenu, 0x200) && tableCount >= 3) {
            int maxPlayableIdx = tableCount - 2;
            int idx = snap.sceneIdx;
            int targetIdx = 1;
            if (idx >= 1 && idx <= maxPlayableIdx) {
                targetIdx = idx + delta;
                if (targetIdx < 1) targetIdx = maxPlayableIdx;
                if (targetIdx > maxPlayableIdx) targetIdx = 1;
            } else {
                targetIdx = (delta < 0) ? maxPlayableIdx : 1;
            }
            int nextScene = table[targetIdx];
            if (nextScene > 0) {
                FnOnLevelSelected(nextScene);
            }
        }

        if (g_state.queuedGodAdvance.exchange(0) != 0 && inPlay && IsReadablePtr(pl, 0x200) && FnPlayNextPanel) {
            WriteMem<uint8_t>(pl + 0x20, 0);
            TraceLine("Executing queued PlayNextPanel on pl=0x%08X playIdx=%d", static_cast<unsigned>(pl), ReadMem<int>(pl + 0x18, -1));
            FnPlayNextPanel(reinterpret_cast<void*>(pl));
        }

        if (g_state.queuedReturnTitle.exchange(0) != 0 && FnOnLevelSelected && IsReadablePtr(levelMenu, 0x200)) {
            FnOnLevelSelected(-1);
        }
    } else {
        g_frEffectiveSpeed = 1.0f;
    }

    EnterCriticalSection(&g_lock);
    g_snapshot = std::move(snap);
    LeaveCriticalSection(&g_lock);
}

void __cdecl Hook_GameManagerUpdate() {
    if (g_origGmUpdate) {
        g_origGmUpdate();
    }
    uintptr_t gm = ReadMem<uintptr_t>(Va(kVaGameManagerPtr), 0);
    RefreshTelemetryAndApplyRuntime(gm);
}

void __cdecl Hook_MarkFail(int panelId, void* pl) {
    bool god = g_state.godMode.load();
    TraceLine("Hook_MarkFail(panelId=%d, pl=0x%08X) god=%d",
              panelId, static_cast<unsigned>(reinterpret_cast<uintptr_t>(pl)), god ? 1 : 0);
    if (god) {
        if (pl && IsReadablePtr(reinterpret_cast<uintptr_t>(pl), 0x24)) {
            WriteMem<uint8_t>(reinterpret_cast<uintptr_t>(pl) + 0x20, 0);
        }
        g_state.queuedGodAdvance.store(1);
        return;
    }
    if (g_origMarkFail) {
        g_origMarkFail(panelId, pl);
    }
}

void __thiscall Hook_StopPlay(void* pl, int a, int b, int c) {
    TraceLine("Hook_StopPlay(pl=0x%08X, %d, %d, %d) ret=0x%08X",
              static_cast<unsigned>(reinterpret_cast<uintptr_t>(pl)),
              a, b, c, static_cast<unsigned>(reinterpret_cast<uintptr_t>(__builtin_return_address(0))));
    if (g_origStopPlay) {
        g_origStopPlay(pl, a, b, c);
    }
}

const uint8_t* __fastcall Hook_GetLockedPanels(int sceneId, int unusedEdx) {
    if (g_state.unlockPanels.load()) {
        return kZeroPanels;
    }
    return g_origGetLockedPanels ? g_origGetLockedPanels(sceneId, unusedEdx) : kZeroPanels;
}

const uint8_t* __fastcall Hook_GetUnmovablePanels(int sceneId, int unusedEdx) {
    if (g_state.unlockPanels.load()) {
        return kZeroPanels;
    }
    return g_origGetUnmovablePanels ? g_origGetUnmovablePanels(sceneId, unusedEdx) : kZeroPanels;
}

uint8_t __fastcall Hook_IsPanelSpecialLocked(int sceneId, int panelId) {
    if (g_state.unlockPanels.load()) {
        return 0;
    }
    return g_origIsPanelSpecialLocked ? g_origIsPanelSpecialLocked(sceneId, panelId) : 0;
}

uint8_t __fastcall Hook_IsPanelImmovable(int sceneId, int panelId) {
    if (g_state.unlockPanels.load()) {
        return 0;
    }
    return g_origIsPanelImmovable ? g_origIsPanelImmovable(sceneId, panelId) : 0;
}

__attribute__((naked)) void __cdecl Hook_PanelLayoutUpdate() {
    __asm__ volatile(
        ".intel_syntax noprefix\n"
        "mulss xmm1, dword ptr [_g_frEffectiveSpeed]\n"
        "jmp dword ptr [_g_frOrigPanelLayoutUpdate]\n"
        ".att_syntax prefix\n");
}

__attribute__((naked)) void __cdecl Hook_SchedulerUpdate() {
    __asm__ volatile(
        ".intel_syntax noprefix\n"
        "mulss xmm1, dword ptr [_g_frEffectiveSpeed]\n"
        "jmp dword ptr [_g_frOrigSchedulerUpdate]\n"
        ".att_syntax prefix\n");
}

void __cdecl Hook_SDL_GL_SwapWindow(void* window) {
    OverlayOnSwapWindow(window);
    if (g_origSdlSwap) {
        g_origSdlSwap(window);
    }
}

int __cdecl Hook_SDL_PollEvent(void* eventPtr) {
    int res = g_origSdlPollEvent ? g_origSdlPollEvent(eventPtr) : 0;
    if (res > 0 && eventPtr) {
        OverlayOnPollEvent(eventPtr, res);
        return res;
    }
    if (res == 0 && eventPtr && OverlayPopInjectedSdlEvent(eventPtr)) {
        return 1;
    }
    return res;
}

bool VerifyFramedBinary() {
    if (!g_exeBase) return false;
    auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(g_exeBase);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(g_exeBase + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;
    return nt->FileHeader.TimeDateStamp == kExpectedTimeDateStamp;
}

template <typename FnPtr>
bool InstallHook(uintptr_t target, LPVOID detour, FnPtr* outOrig, const char* name) {
    MH_STATUS s = MH_CreateHook(reinterpret_cast<LPVOID>(target), detour, reinterpret_cast<LPVOID*>(outOrig));
    if (s != MH_OK) {
        LogLine("MH_CreateHook(%s @ 0x%08X) failed: %d", name, static_cast<unsigned>(target), static_cast<int>(s));
        return false;
    }
    return true;
}

} // namespace

void LogLine(const char* fmt, ...) {
    wchar_t path[MAX_PATH] = {};
    if (!GetLogPath(path, MAX_PATH)) return;
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"a") != 0 || !f) return;

    va_list args;
    va_start(args, fmt);
    std::vfprintf(f, fmt, args);
    va_end(args);
    std::fputc('\n', f);
    std::fclose(f);
}

void TraceLine(const char* fmt, ...) {
    char envBuf[8] = {};
    if (GetEnvironmentVariableA("FRAMED_SELFTEST_LOG", envBuf, sizeof(envBuf)) == 0) {
        return;
    }
    wchar_t path[MAX_PATH] = {};
    if (!GetLogPath(path, MAX_PATH)) return;
    FILE* f = nullptr;
    if (_wfopen_s(&f, path, L"a") != 0 || !f) return;

    va_list args;
    va_start(args, fmt);
    std::vfprintf(f, fmt, args);
    va_end(args);
    std::fputc('\n', f);
    std::fclose(f);
}

void LoadConfigIni() {
    wchar_t ini[MAX_PATH] = {};
    if (!GetIniPath(ini, MAX_PATH)) return;
    if (GetFileAttributesW(ini) == INVALID_FILE_ATTRIBUTES) return;

    g_state.godMode.store(GetPrivateProfileIntW(L"Trainer", L"GodMode", 0, ini) != 0);
    g_state.unlockAll.store(GetPrivateProfileIntW(L"Trainer", L"UnlockAll", 0, ini) != 0);
    g_state.unlockPanels.store(GetPrivateProfileIntW(L"Trainer", L"UnlockPanels", 0, ini) != 0);
    g_state.freeEdit.store(GetPrivateProfileIntW(L"Trainer", L"FreeEdit", 0, ini) != 0);
    int sp = static_cast<int>(GetPrivateProfileIntW(L"Trainer", L"SpeedIdx", 0, ini));
    if (sp < 0 || sp >= kSpeedStepCount) sp = 0;
    g_state.speedIdx.store(sp);
    g_state.showEsp.store(GetPrivateProfileIntW(L"Trainer", L"ShowEsp", 0, ini) != 0);
    g_state.showMenu.store(GetPrivateProfileIntW(L"Trainer", L"ShowMenu", 1, ini) != 0);
    g_state.menuLangVi.store(GetPrivateProfileIntW(L"Trainer", L"MenuLangVi", 0, ini) != 0);
    if (g_state.unlockAll.load()) {
        g_state.queuedApplyUnlock.store(1);
    }
}

void SaveConfigIni() {
    wchar_t ini[MAX_PATH] = {};
    if (!GetIniPath(ini, MAX_PATH)) return;

    auto writeInt = [&](const wchar_t* key, int val) {
        wchar_t buf[32] = {};
        swprintf_s(buf, L"%d", val);
        WritePrivateProfileStringW(L"Trainer", key, buf, ini);
    };
    writeInt(L"GodMode", g_state.godMode.load() ? 1 : 0);
    writeInt(L"UnlockAll", g_state.unlockAll.load() ? 1 : 0);
    writeInt(L"UnlockPanels", g_state.unlockPanels.load() ? 1 : 0);
    writeInt(L"FreeEdit", g_state.freeEdit.load() ? 1 : 0);
    writeInt(L"SpeedIdx", g_state.speedIdx.load());
    writeInt(L"ShowEsp", g_state.showEsp.load() ? 1 : 0);
    writeInt(L"ShowMenu", g_state.showMenu.load() ? 1 : 0);
    writeInt(L"MenuLangVi", g_state.menuLangVi.load() ? 1 : 0);
}

void HandleHotkeyAction(int fKeyNumber) {
    bool configChanged = true;
    switch (fKeyNumber) {
        case 1:
            g_state.godMode.store(!g_state.godMode.load());
            break;
        case 2: {
            bool next = !g_state.unlockAll.load();
            g_state.unlockAll.store(next);
            if (next) g_state.queuedApplyUnlock.store(1);
            break;
        }
        case 3:
            g_state.unlockPanels.store(!g_state.unlockPanels.load());
            break;
        case 4:
            g_state.freeEdit.store(!g_state.freeEdit.load());
            break;
        case 5: {
            int next = (g_state.speedIdx.load() + 1) % kSpeedStepCount;
            g_state.speedIdx.store(next);
            break;
        }
        case 6:
            g_state.showEsp.store(!g_state.showEsp.load());
            break;
        case 7:
            g_state.queuedSolve.store(1);
            configChanged = false;
            break;
        case 8:
            g_state.queuedLevelDelta.store(-1);
            configChanged = false;
            break;
        case 9:
            g_state.queuedLevelDelta.store(1);
            configChanged = false;
            break;
        case 10:
            g_state.queuedToggleFF.store(1);
            configChanged = false;
            break;
        case 11:
            g_state.showMenu.store(!g_state.showMenu.load());
            break;
        case 12:
            g_state.menuLangVi.store(!g_state.menuLangVi.load());
            break;
        default:
            configChanged = false;
            break;
    }
    if (configChanged) {
        SaveConfigIni();
    }
}

void CopyTelemetry(TelemetrySnapshot& out) {
    if (!g_lockInit) return;
    EnterCriticalSection(&g_lock);
    out = g_snapshot;
    LeaveCriticalSection(&g_lock);
}

bool InitHooks() {
    if (!g_lockInit) {
        InitializeCriticalSection(&g_lock);
        g_lockInit = true;
    }

    g_exeBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    bool matched = VerifyFramedBinary();
    EnterCriticalSection(&g_lock);
    g_snapshot.binaryMatched = matched;
    LeaveCriticalSection(&g_lock);

    if (!matched) {
        LogLine("Framed.exe PE signature/timestamp mismatch; hooks disabled for safety.");
        return false;
    }

    // Wait briefly until SDL2.dll is loaded and exports are resolvable
    HMODULE hSdl = nullptr;
    for (int i = 0; i < 100 && g_state.running.load(); ++i) {
        hSdl = GetModuleHandleA("SDL2.dll");
        if (hSdl) break;
        Sleep(25);
    }
    if (!hSdl) {
        LogLine("SDL2.dll not loaded in time.");
        return false;
    }

    void* pSwap = reinterpret_cast<void*>(GetProcAddress(hSdl, "SDL_GL_SwapWindow"));
    void* pPoll = reinterpret_cast<void*>(GetProcAddress(hSdl, "SDL_PollEvent"));
    if (!pSwap || !pPoll) {
        LogLine("SDL_GL_SwapWindow / SDL_PollEvent not resolved.");
        return false;
    }

    LoadConfigIni();

    FnSaveProgress = reinterpret_cast<PFN_ThisVoid>(Va(kVaSaveProgress));
    FnOnLevelComplete = reinterpret_cast<PFN_ThisInt>(Va(kVaOnLevelComplete));
    FnOnLevelSelected = reinterpret_cast<PFN_StdInt>(Va(kVaOnLevelSelected));
    FnSetFastForward = reinterpret_cast<PFN_ThisByte>(Va(kVaSetFastForward));
    FnScrollViewSetUnlocked = reinterpret_cast<PFN_SetUnlocked>(Va(kVaScrollViewSetUnlocked));
    FnGetPanelCount = reinterpret_cast<PFN_GetPanelCount>(Va(kVaGetPanelCount));
    FnPanelSuccess = reinterpret_cast<PFN_MarkFail>(Va(kVaPanelSuccess));
    FnPlayNextPanel = reinterpret_cast<PFN_ThisVoid>(Va(kVaPlayNextPanel));

    if (MH_Initialize() != MH_OK) {
        LogLine("MH_Initialize failed.");
        return false;
    }
    g_mhInit = true;

    InstallHook(Va(kVaGameManagerUpdate), reinterpret_cast<LPVOID>(Hook_GameManagerUpdate), &g_origGmUpdate, "GmUpdate");
    InstallHook(Va(kVaPanelLayoutUpdate), reinterpret_cast<LPVOID>(Hook_PanelLayoutUpdate), &g_frOrigPanelLayoutUpdate, "PlUpdate");
    InstallHook(Va(kVaSchedulerUpdate), reinterpret_cast<LPVOID>(Hook_SchedulerUpdate), &g_frOrigSchedulerUpdate, "SchedUpdate");
    InstallHook(Va(kVaPanelLayoutMarkFail), reinterpret_cast<LPVOID>(Hook_MarkFail), &g_origMarkFail, "MarkFail");
    InstallHook(Va(kVaPanelLayoutStopPlay), reinterpret_cast<LPVOID>(Hook_StopPlay), &g_origStopPlay, "StopPlay");
    InstallHook(Va(kVaGetLockedPanels), reinterpret_cast<LPVOID>(Hook_GetLockedPanels), &g_origGetLockedPanels, "GetLocked");
    InstallHook(Va(kVaGetUnmovablePanels), reinterpret_cast<LPVOID>(Hook_GetUnmovablePanels), &g_origGetUnmovablePanels, "GetUnmovable");
    InstallHook(Va(kVaIsPanelSpecialLocked), reinterpret_cast<LPVOID>(Hook_IsPanelSpecialLocked), &g_origIsPanelSpecialLocked, "SpecialLock");
    InstallHook(Va(kVaIsPanelImmovable), reinterpret_cast<LPVOID>(Hook_IsPanelImmovable), &g_origIsPanelImmovable, "Immovable");

    MH_CreateHook(pSwap, reinterpret_cast<LPVOID>(Hook_SDL_GL_SwapWindow), reinterpret_cast<LPVOID*>(&g_origSdlSwap));
    MH_CreateHook(pPoll, reinterpret_cast<LPVOID>(Hook_SDL_PollEvent), reinterpret_cast<LPVOID*>(&g_origSdlPollEvent));

    if (MH_EnableHook(MH_ALL_HOOKS) != MH_OK) {
        LogLine("MH_EnableHook(MH_ALL_HOOKS) failed.");
        return false;
    }

    EnterCriticalSection(&g_lock);
    g_snapshot.hooksReady = true;
    LeaveCriticalSection(&g_lock);
    TraceLine("InitHooks OK: base=0x%08X sdl=0x%08X swap=0x%08X poll=0x%08X",
              static_cast<unsigned>(g_exeBase),
              static_cast<unsigned>(reinterpret_cast<uintptr_t>(hSdl)),
              static_cast<unsigned>(reinterpret_cast<uintptr_t>(pSwap)),
              static_cast<unsigned>(reinterpret_cast<uintptr_t>(pPoll)));
    return true;
}

void ShutdownHooks() {
    OverlayShutdown();
    if (g_mhInit) {
        MH_DisableHook(MH_ALL_HOOKS);
        MH_Uninitialize();
        g_mhInit = false;
    }
    if (g_lockInit) {
        DeleteCriticalSection(&g_lock);
        g_lockInit = false;
    }
}

} // namespace fr
