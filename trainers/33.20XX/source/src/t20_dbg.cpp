/* DEBUG build only (-DT20_DEBUG): file-command mini debugger used to find the game's values. Never shipped.
 * Commands (one per line) are read from <game>\t20_cmd.txt and the file is deleted afterwards; answers go to t20_trainer.log.
 *   rd ADDR LEN            hex dump (ADDR is an absolute hex address, or +RVA relative to the exe base)
 *   wr ADDR HEXBYTES       write bytes
 *   watch ADDR LEN w|rw|x  hardware watchpoint on all threads (DR0..DR3), hits logged by the VEH
 *   unwatch                clear all watchpoints and print the per-EIP summary
 *   wi32 ADDR VALUE        write a 32-bit int      wf32 ADDR VALUE   write a float
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t20.h"

#ifdef T20_DEBUG
static volatile LONG g_active;
static DWORD g_dr7;
static DWORD g_addr[4]; static int g_nw;
struct Sum { DWORD eip; LONG n; };
static Sum g_sum[256]; static volatile LONG g_nsum;
static volatile LONG g_hits;
static uintptr_t g_base;

static uintptr_t parse_addr(const char *s) {
    if (s[0] == '+') return g_base + (uintptr_t)strtoul(s + 1, NULL, 16);
    return (uintptr_t)strtoul(s, NULL, 16);
}

static LONG CALLBACK veh(EXCEPTION_POINTERS *ep) {
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP) return EXCEPTION_CONTINUE_SEARCH;
    CONTEXT *c = ep->ContextRecord;
    if (!(c->Dr6 & 0xF)) return EXCEPTION_CONTINUE_SEARCH;
    DWORD eip = c->Eip; int which = (int)(c->Dr6 & 0xF);
    c->Dr6 = 0;
    LONG n = InterlockedIncrement(&g_hits);
    bool found = false;
    for (LONG i = 0; i < g_nsum; i++) if (g_sum[i].eip == eip) { g_sum[i].n++; found = true; break; }
    if (!found && g_nsum < 256) { g_sum[g_nsum].eip = eip; g_sum[g_nsum].n = 1; InterlockedIncrement(&g_nsum); }
    if (n <= 200 || (!found)) {
        DWORD *sp = (DWORD *)c->Esp;
        t20_log("WATCH hit%d tid=%lu eip=%08lX (rva %08lX) dr6=%x eax=%08lX ecx=%08lX edx=%08lX ebx=%08lX esi=%08lX edi=%08lX ebp=%08lX esp=%08lX ret=%08lX %08lX %08lX",
                (int)n, GetCurrentThreadId(), (unsigned long)eip, (unsigned long)(eip - g_base), which, c->Eax, c->Ecx, c->Edx, c->Ebx, c->Esi, c->Edi, c->Ebp, c->Esp,
                IsBadReadPtr(sp, 12) ? 0 : sp[0], IsBadReadPtr(sp, 12) ? 0 : sp[1], IsBadReadPtr(sp, 12) ? 0 : sp[2]);
    }
    return EXCEPTION_CONTINUE_EXECUTION;
}

static void apply_all(void) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snap == INVALID_HANDLE_VALUE) return;
    THREADENTRY32 te; te.dwSize = sizeof te;
    DWORD pid = GetCurrentProcessId(), me = GetCurrentThreadId();
    if (Thread32First(snap, &te)) do {
        if (te.th32OwnerProcessID != pid || te.th32ThreadID == me) continue;
        HANDLE h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_SET_CONTEXT, FALSE, te.th32ThreadID);
        if (!h) continue;
        if (SuspendThread(h) != (DWORD)-1) {
            CONTEXT c; memset(&c, 0, sizeof c); c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
            if (GetThreadContext(h, &c)) {
                c.Dr0 = g_addr[0]; c.Dr1 = g_addr[1]; c.Dr2 = g_addr[2]; c.Dr3 = g_addr[3]; c.Dr7 = g_dr7; c.Dr6 = 0;
                SetThreadContext(h, &c);
            }
            ResumeThread(h);
        }
        CloseHandle(h);
    } while (Thread32Next(snap, &te));
    CloseHandle(snap);
}

static void dump_sum(void) {
    t20_log("WATCH summary: %ld hits, %ld distinct eips", (long)g_hits, (long)g_nsum);
    for (LONG i = 0; i < g_nsum; i++) t20_log("  eip %08lX rva %08lX x%ld", (unsigned long)g_sum[i].eip, (unsigned long)(g_sum[i].eip - g_base), (long)g_sum[i].n);
}

static void cmd_line(char *line) {
    char *tok[6]; int n = 0;
    for (char *p = strtok(line, " \t\r\n"); p && n < 6; p = strtok(NULL, " \t\r\n")) tok[n++] = p;
    if (!n) return;
    if (!strcmp(tok[0], "rd") && n >= 3) {
        uintptr_t a = parse_addr(tok[1]); int len = atoi(tok[2]); if (len > 4096) len = 4096;
        char out[9000]; int o = 0;
        if (IsBadReadPtr((void *)a, len)) { t20_log("rd %08lX: unreadable", (unsigned long)a); return; }
        for (int i = 0; i < len; i++) o += sprintf(out + o, "%02X%s", ((unsigned char *)a)[i], (i & 15) == 15 ? "\n" : " ");
        t20_log("rd %08lX %d:\n%s", (unsigned long)a, len, out);
    } else if (!strcmp(tok[0], "wr") && n >= 3) {
        uintptr_t a = parse_addr(tok[1]); const char *h = tok[2]; int len = (int)strlen(h) / 2; DWORD old;
        if (VirtualProtect((void *)a, len, PAGE_EXECUTE_READWRITE, &old)) {
            for (int i = 0; i < len; i++) { char b[3] = { h[i * 2], h[i * 2 + 1], 0 }; ((unsigned char *)a)[i] = (unsigned char)strtoul(b, NULL, 16); }
            VirtualProtect((void *)a, len, old, &old); t20_log("wr %08lX %d bytes ok", (unsigned long)a, len);
        } else t20_log("wr %08lX failed", (unsigned long)a);
    } else if (!strcmp(tok[0], "wi32") && n >= 3) {
        uintptr_t a = parse_addr(tok[1]); if (!IsBadWritePtr((void *)a, 4)) { *(int *)a = (int)strtol(tok[2], NULL, 0); t20_log("wi32 %08lX = %s", (unsigned long)a, tok[2]); }
    } else if (!strcmp(tok[0], "wf32") && n >= 3) {
        uintptr_t a = parse_addr(tok[1]); if (!IsBadWritePtr((void *)a, 4)) { *(float *)a = (float)atof(tok[2]); t20_log("wf32 %08lX = %s", (unsigned long)a, tok[2]); }
    } else if (!strcmp(tok[0], "watch") && n >= 4 && g_nw < 4) {
        uintptr_t a = parse_addr(tok[1]); int len = atoi(tok[2]); int rw = !strcmp(tok[3], "x") ? 0 : !strcmp(tok[3], "rw") ? 3 : 1;
        int lenbits = len == 1 ? 0 : len == 2 ? 1 : 3;
        int i = g_nw++;
        g_addr[i] = (DWORD)a;
        g_dr7 |= (1u << (i * 2)) | ((DWORD)rw << (16 + i * 4)) | ((DWORD)(rw == 0 ? 0 : lenbits) << (18 + i * 4));
        g_active = 1; g_hits = 0; g_nsum = 0;
        apply_all();
        t20_log("watch %d: %08lX len %d mode %s dr7=%08lX", i, (unsigned long)a, len, tok[3], (unsigned long)g_dr7);
    } else if (!strcmp(tok[0], "unwatch")) {
        g_dr7 = 0; memset(g_addr, 0, sizeof g_addr); g_nw = 0; apply_all(); g_active = 0; dump_sum();
    } else t20_log("cmd: unknown or short: %s", tok[0]);
}

static DWORD WINAPI dbg_thread(LPVOID) {
    char path[MAX_PATH]; snprintf(path, sizeof path, "%s\\t20_cmd.txt", t20_dir());
    g_base = (uintptr_t)GetModuleHandleA(NULL);
    AddVectoredExceptionHandler(1, veh);
    t20_log("dbg: command channel ready (base %08lX)", (unsigned long)g_base);
    for (int tick = 0;; tick++) {
        Sleep(200);
        if (g_active && tick % 5 == 0) apply_all();         /* pick up new threads */
        HANDLE f = CreateFileA(path, GENERIC_READ | DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
        if (f == INVALID_HANDLE_VALUE) continue;
        char buf[4096]; DWORD got = 0; ReadFile(f, buf, sizeof buf - 1, &got, NULL); buf[got] = 0;
        CloseHandle(f); DeleteFileA(path);
        for (char *l = strtok(buf, "\n"); l; l = strtok(NULL, "\n")) { char tmp[512]; snprintf(tmp, sizeof tmp, "%s", l); cmd_line(tmp); }
    }
}
extern "C" void t20_dbg_start(void) { CreateThread(NULL, 0, dbg_thread, NULL, 0, NULL); }
#else
extern "C" void t20_dbg_start(void) {}
#endif
