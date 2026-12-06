#pragma once

#include <atomic>
#include <cstdint>
#include <vector>

namespace fr {

// Original PE metadata verified on GOG FRAMED Collection (bin/Framed.exe)
constexpr uint32_t kOrigImageBase = 0x00400000u;
constexpr uint32_t kExpectedTimeDateStamp = 0x5B483FE0u;

// Verified Virtual Addresses under kOrigImageBase
constexpr uint32_t kVaGameManagerPtr = 0x014BD02Cu;
constexpr uint32_t kVaVirtualWidth   = 0x014AE338u;
constexpr uint32_t kVaVirtualHeight  = 0x014AE334u;
constexpr uint32_t kVaTableFramed1   = 0x012AA2E0u; // 47 ints
constexpr uint32_t kVaTableFramed2   = 0x012AA140u; // 46 ints

constexpr uint32_t kVaGameManagerUpdate     = 0x01070740u; // void __cdecl()
constexpr uint32_t kVaSaveProgress          = 0x0106F120u; // void __thiscall(gm)
constexpr uint32_t kVaOnLevelComplete       = 0x01074E50u; // void __thiscall(gm, int sceneId)
constexpr uint32_t kVaOnLevelSelected       = 0x01075820u; // void __stdcall(int sceneId)
constexpr uint32_t kVaSetFastForward        = 0x01075C90u; // void __thiscall(gm, uint8_t on)
constexpr uint32_t kVaScrollViewSetUnlocked = 0x010AF480u; // void __thiscall(sv, int maxLevel, uint8_t completed)
constexpr uint32_t kVaPanelLayoutUpdate     = 0x01087690u; // ecx=pl, xmm1=dt
constexpr uint32_t kVaSchedulerUpdate       = 0x010A2D40u; // xmm1=dt
constexpr uint32_t kVaPanelLayoutStopPlay   = 0x0108D6C0u; // void __thiscall(pl, int, int, int)
constexpr uint32_t kVaPanelSuccess          = 0x0108E460u; // void __cdecl(int panelId, void* pl)
constexpr uint32_t kVaPanelLayoutMarkFail   = 0x0108E880u; // void __cdecl(int panelId, void* pl)
constexpr uint32_t kVaPlayNextPanel         = 0x01092AD0u; // void __thiscall(void* pl)
constexpr uint32_t kVaGetLockedPanels       = 0x01098F20u; // const uint8_t* __fastcall(int sceneId)
constexpr uint32_t kVaGetUnmovablePanels    = 0x01099910u; // const uint8_t* __fastcall(int sceneId)
constexpr uint32_t kVaIsPanelSpecialLocked  = 0x0109CC60u; // uint8_t __fastcall(int sceneId, int panelId)
constexpr uint32_t kVaIsPanelImmovable      = 0x0109CF40u; // uint8_t __fastcall(int sceneId, int panelId)
constexpr uint32_t kVaGetPanelCount         = 0x010987D0u; // int __fastcall(int sceneId)

constexpr uint32_t kVaStopPlayFailRet1      = 0x01091DADu;
constexpr uint32_t kVaStopPlayFailRet2      = 0x01092E9Au;

inline constexpr float kSpeedSteps[] = {1.0f, 2.0f, 3.0f, 4.0f, 0.5f};
inline constexpr int kSpeedStepCount = 5;

struct PanelInfo {
    int id = 0;
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    uint8_t interactable = 0;
    uint8_t runtimeLocked = 0;
    bool staticLocked = false;
    bool staticFixed = false;
};

struct TelemetrySnapshot {
    bool hooksReady = false;
    bool binaryMatched = false;
    bool gmValid = false;
    bool plValid = false;
    int activeGame = 0;       // 0 = FRAMED 1, 1 = FRAMED 2
    int sceneId = 0;
    int sceneIdx = -1;        // 1-based playable index
    int sceneTotal = 0;       // total playable scenes in active game
    int gameState = 0;        // 3=Title, 4=Playing, 5=LevelSelect, 8=Credits
    int playIndex = -1;       // -1=Editing, >=0 playing panel idx
    bool didFail = false;
    bool fastForward = false;
    int highestUnlocked = 0;
    bool gameCompleted = false;
    int virtW = 1280;
    int virtH = 720;
    std::vector<PanelInfo> panels;
};

struct TrainerState {
    std::atomic<bool> godMode{false};
    std::atomic<bool> unlockAll{false};
    std::atomic<bool> unlockPanels{false};
    std::atomic<bool> freeEdit{false};
    std::atomic<int> speedIdx{0};
    std::atomic<bool> showEsp{false};
    std::atomic<bool> showMenu{true};
    std::atomic<bool> menuLangVi{false};
    std::atomic<bool> running{true};
    std::atomic<int> queuedSolve{0};
    std::atomic<int> queuedLevelDelta{0};
    std::atomic<int> queuedToggleFF{0};
    std::atomic<int> queuedApplyUnlock{0};
    std::atomic<int> queuedReturnTitle{0};
    std::atomic<int> queuedGodAdvance{0};

    float CurrentSpeed() const {
        int idx = speedIdx.load();
        if (idx < 0 || idx >= kSpeedStepCount) idx = 0;
        return kSpeedSteps[idx];
    }
};

extern TrainerState g_state;
extern uintptr_t g_exeBase;

inline uintptr_t Va(uint32_t origVa) {
    return g_exeBase + static_cast<uintptr_t>(origVa - kOrigImageBase);
}

bool InitHooks();
void ShutdownHooks();

void LoadConfigIni();
void SaveConfigIni();
void LogLine(const char* fmt, ...);
void TraceLine(const char* fmt, ...);

void HandleHotkeyAction(int fKeyNumber); // 1..12
void CopyTelemetry(TelemetrySnapshot& out);

// Overlay hooks implemented in fr_overlay.cpp
void OverlayOnSwapWindow(void* sdlWindow);
void OverlayOnPollEvent(void* sdlEvent, int pollResult);
bool OverlayPopInjectedSdlEvent(void* outSdlEvent);
void OverlayShutdown();

} // namespace fr
