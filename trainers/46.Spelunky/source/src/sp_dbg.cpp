/* DEBUG build only (-DSP_DEBUG): file-command mini debugger used to find the game's values. Never shipped.
 * Commands (one per line) are read from <game>\sp_cmd.txt and the file is deleted afterwards; answers go to sp_trainer.log.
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
#include "sp.h"

#ifdef SP_DEBUG
static volatile LONG g_active;
static DWORD g_dr7;
static DWORD g_addr[4]; static int g_nw;
struct Sum { DWORD eip; LONG n; };
static Sum g_sum[256]; static volatile LONG g_nsum;
static volatile LONG g_hits;
static uintptr_t g_base;
static volatile LONG g_trace;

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
        sp_log("WATCH hit%d tid=%lu eip=%08lX (rva %08lX) dr6=%x eax=%08lX ecx=%08lX edx=%08lX ebx=%08lX esi=%08lX edi=%08lX ebp=%08lX esp=%08lX ret=%08lX %08lX %08lX",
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
    sp_log("WATCH summary: %ld hits, %ld distinct eips", (long)g_hits, (long)g_nsum);
    for (LONG i = 0; i < g_nsum; i++) sp_log("  eip %08lX rva %08lX x%ld", (unsigned long)g_sum[i].eip, (unsigned long)(g_sum[i].eip - g_base), (long)g_sum[i].n);
}

static void cmd_line(char *line) {
    char *tok[6]; int n = 0;
    for (char *p = strtok(line, " \t\r\n"); p && n < 6; p = strtok(NULL, " \t\r\n")) tok[n++] = p;
    if (!n) return;
    if (!strcmp(tok[0], "rd") && n >= 3) {
        uintptr_t a = parse_addr(tok[1]); int len = atoi(tok[2]); if (len > 4096) len = 4096;
        if (IsBadReadPtr((void *)a, len)) { sp_log("rd %08lX: unreadable", (unsigned long)a); return; }
        for (int i = 0; i < len; i += 16) {      /* one log line per 16 bytes (the log line buffer is small) */
            char out[80]; int o = 0;
            for (int j = i; j < len && j < i + 16; j++) o += sprintf(out + o, "%02X ", ((unsigned char *)a)[j]);
            sp_log("rd %08lX+%03X: %s", (unsigned long)a, i, out);
        }
    } else if (!strcmp(tok[0], "pl")) {         /* dump player 1 entity and its data block; "pl TAG" labels the dump */
        uint8_t **h = (uint8_t **)(g_base + 0x131330); uint8_t *hp = IsBadReadPtr(h, 4) ? NULL : *h;
        uint8_t *p = (hp && !IsBadReadPtr(hp + 0x30, 4)) ? *(uint8_t **)(hp + 0x30) : NULL;
        if (!p || IsBadReadPtr(p, 0x300)) { sp_log("pl: no player"); return; }
        uint8_t *d = *(uint8_t **)(p + 0x280);
        sp_log("PL %s ent=%p data=%p", n > 1 ? tok[1] : "", (void *)p, (void *)d);
        for (int i = 0; i < 0x2c0; i += 16) {
            char out[80]; int o = 0;
            for (int j = 0; j < 16; j++) o += sprintf(out + o, "%02X ", p[i + j]);
            sp_log("E %03X: %s", i, out);
        }
        if (d && !IsBadReadPtr(d, 0x100)) for (int i = 0; i < 0x100; i += 16) {
            char out[80]; int o = 0;
            for (int j = 0; j < 16; j++) o += sprintf(out + o, "%02X ", d[i + j]);
            sp_log("D %03X: %s", i, out);
        }
    } else if (!strcmp(tok[0], "ents")) {       /* "ents H|G [LIMIT]": scan HOLDER (H) or GS (G) memory for pointers that look like entities */
        uint8_t *root = *(uint8_t **)(g_base + (n > 1 && tok[1][0] == 'G' ? 0x13128c : 0x131330));
        size_t span = (n > 1 && tok[1][0] == 'G') ? 0x450000 : 0x10000; int lim = n > 2 ? atoi(tok[2]) : 80, cnt = 0;
        static uint8_t *seen[4096]; int ns = 0;
        for (size_t o = 0; root && o + 4 <= span && cnt < lim; o += 4) {
            if (IsBadReadPtr(root + o, 4)) { o = (o | 0xFFF); continue; }
            uint8_t *q = *(uint8_t **)(root + o);
            if ((uintptr_t)q < 0x100000 || (uintptr_t)q > 0x7FFE0000u || ((uintptr_t)q & 3) || IsBadReadPtr(q, 0x290)) continue;
            uintptr_t vt = *(uintptr_t *)q;
            if (vt < g_base + 0x100000 || vt > g_base + 0x130000) continue;
            float x = *(float *)(q + 0x30), y = *(float *)(q + 0x34);
            if (!(x > -50 && x < 500 && y > -50 && y < 500)) continue;
            bool dup = false; for (int i = 0; i < ns; i++) if (seen[i] == q) { dup = true; break; }
            if (dup || ns >= 4096) continue;
            seen[ns++] = q; cnt++;
            sp_log("ENT %c+%05X p=%p vt=%08lX type=%d cls=%d x=%.2f y=%.2f hp=%d", n > 1 ? tok[1][0] : 'H', (unsigned)o, q, (unsigned long)(vt - g_base + 0x400000),
                   *(int *)(q + 8), *(int *)(q + 0xc), x, y, *(int *)(q + 0x140));
        }
        sp_log("ents done: %d found", cnt);    } else if (!strcmp(tok[0], "scan")) {       /* "scan [CLS]": heap scan for objects whose first dword is a vtable in the exe's .rdata; per vtable: count + class ids; with CLS: list those objects */
        struct VT { DWORD vt; int n; int ncls; int cls[24]; } vts[64]; int nv = 0; memset(vts, 0, sizeof vts);
        float px = 0, py = 0; { uint8_t *hh = *(uint8_t **)(g_base + 0x131330); uint8_t *pp = (hh && !IsBadReadPtr(hh + 0x30, 4)) ? *(uint8_t **)(hh + 0x30) : NULL; if (pp && !IsBadReadPtr(pp, 0x40)) { px = *(float *)(pp + 0x30); py = *(float *)(pp + 0x34); } }
        int want = n > 1 ? atoi(tok[1]) : -1, listed = 0; DWORD lo = (DWORD)g_base + 0x100000, hi = (DWORD)g_base + 0x130000;
        MEMORY_BASIC_INFORMATION mbi; uint8_t *a = (uint8_t *)0x10000;
        while (a < (uint8_t *)0x7FFE0000 && VirtualQuery(a, &mbi, sizeof mbi)) {
            uint8_t *b = (uint8_t *)mbi.BaseAddress, *e = b + mbi.RegionSize;
            if (mbi.State == MEM_COMMIT && mbi.Type == MEM_PRIVATE && (mbi.Protect == PAGE_READWRITE)) {
                for (uint8_t *q = b; q + 0x290 <= e; q += 4) {
                    DWORD v = *(DWORD *)q; if (v < lo || v >= hi) continue;
                    float x = *(float *)(q + 0x30), y = *(float *)(q + 0x34);
                    if (!(x > -50 && x < 500 && y > -50 && y < 500)) continue;
                    int cls = *(int *)(q + 0xc); int k = 0;
                    for (; k < nv; k++) if (vts[k].vt == v) break;
                    if (k == nv) { if (nv >= 64) continue; vts[nv++].vt = v; }
                    vts[k].n++;
                    int j = 0; for (; j < vts[k].ncls; j++) if (vts[k].cls[j] == cls) break;
                    if (j == vts[k].ncls && j < 24) vts[k].cls[vts[k].ncls++] = cls;
                    if (want == -3 && listed < 80 && (x - px < 14 && px - x < 14) && (y - py < 5 && py - y < 5) && *(int *)(q + 8) >= 0 && *(int *)(q + 8) < 16) { listed++; sp_log("NEAR p=%p vt=%08lX type=%d cls=%d x=%.2f y=%.2f hp=%d v14c=%d", q, (unsigned long)(v - g_base + 0x400000), *(int *)(q + 8), cls, x, y, *(int *)(q + 0x140), *(int *)(q + 0x14c)); }
                    if (want == -2) { int val = *(int *)(q + 0x14c); if (val >= 100 && val <= 100000 && listed < 40) { listed++; sp_log("VAL p=%p vt=%08lX type=%d cls=%d x=%.2f y=%.2f hp=%d value=%d", q, (unsigned long)(v - g_base + 0x400000), *(int *)(q + 8), cls, x, y, *(int *)(q + 0x140), val); } }
                    if (want >= 0 && cls == want && listed < 40) { listed++; sp_log("OBJ p=%p vt=%08lX type=%d cls=%d x=%.2f y=%.2f hp=%d", q, (unsigned long)(v - g_base + 0x400000), *(int *)(q + 8), cls, x, y, *(int *)(q + 0x140)); }
                }
            }
            a = e;
        }
        for (int k = 0; k < nv; k++) {
            char out[400]; int o = sprintf(out, "VT %08lX n=%d cls:", (unsigned long)(vts[k].vt - g_base + 0x400000), vts[k].n);
            for (int j = 0; j < vts[k].ncls && o < 360; j++) o += sprintf(out + o, " %d", vts[k].cls[j]);
            sp_log("%s", out);
        }
        sp_log("scan done: %d vtables", nv);
    } else if (!strcmp(tok[0], "find") && n >= 2) {   /* "find HEXVAL": every committed read/write dword equal to HEXVAL (module-relative +offset for exe data) */
        DWORD val = (DWORD)strtoul(tok[1], NULL, 16); int hits = 0;
        MEMORY_BASIC_INFORMATION mbi; uint8_t *a = (uint8_t *)0x10000;
        while (a < (uint8_t *)0x7FFE0000 && VirtualQuery(a, &mbi, sizeof mbi) && hits < 40) {
            uint8_t *b = (uint8_t *)mbi.BaseAddress, *e = b + mbi.RegionSize;
            if (mbi.State == MEM_COMMIT && (mbi.Protect == PAGE_READWRITE)) {
                for (uint8_t *q = b; q + 4 <= e && hits < 40; q += 4) if (*(DWORD *)q == val) { hits++; sp_log("FIND %08lX at %p (exe+%lX) region %p size %lX", (unsigned long)val, q, (unsigned long)((uintptr_t)q - g_base), b, (unsigned long)mbi.RegionSize); }
            }
            a = e;
        }
        sp_log("find done: %d hits", hits);
    } else if (!strcmp(tok[0], "trace") && n >= 2) {
        g_trace = atoi(tok[1]); sp_log("trace %d frames", g_trace);
    } else if (!strcmp(tok[0], "wr") && n >= 3) {
        uintptr_t a = parse_addr(tok[1]); const char *h = tok[2]; int len = (int)strlen(h) / 2; DWORD old;
        if (VirtualProtect((void *)a, len, PAGE_EXECUTE_READWRITE, &old)) {
            for (int i = 0; i < len; i++) { char b[3] = { h[i * 2], h[i * 2 + 1], 0 }; ((unsigned char *)a)[i] = (unsigned char)strtoul(b, NULL, 16); }
            VirtualProtect((void *)a, len, old, &old); sp_log("wr %08lX %d bytes ok", (unsigned long)a, len);
        } else sp_log("wr %08lX failed", (unsigned long)a);
    } else if (!strcmp(tok[0], "wi32") && n >= 3) {
        uintptr_t a = parse_addr(tok[1]); if (!IsBadWritePtr((void *)a, 4)) { *(int *)a = (int)strtol(tok[2], NULL, 0); sp_log("wi32 %08lX = %s", (unsigned long)a, tok[2]); }
    } else if (!strcmp(tok[0], "wf32") && n >= 3) {
        uintptr_t a = parse_addr(tok[1]); if (!IsBadWritePtr((void *)a, 4)) { *(float *)a = (float)atof(tok[2]); sp_log("wf32 %08lX = %s", (unsigned long)a, tok[2]); }
    } else if (!strcmp(tok[0], "watch") && n >= 4 && g_nw < 4) {
        uintptr_t a = parse_addr(tok[1]); int len = atoi(tok[2]); int rw = !strcmp(tok[3], "x") ? 0 : !strcmp(tok[3], "rw") ? 3 : 1;
        int lenbits = len == 1 ? 0 : len == 2 ? 1 : 3;
        int i = g_nw++;
        g_addr[i] = (DWORD)a;
        g_dr7 |= (1u << (i * 2)) | ((DWORD)rw << (16 + i * 4)) | ((DWORD)(rw == 0 ? 0 : lenbits) << (18 + i * 4));
        g_active = 1; g_hits = 0; g_nsum = 0;
        apply_all();
        sp_log("watch %d: %08lX len %d mode %s dr7=%08lX", i, (unsigned long)a, len, tok[3], (unsigned long)g_dr7);
    } else if (!strcmp(tok[0], "unwatch")) {
        g_dr7 = 0; memset(g_addr, 0, sizeof g_addr); g_nw = 0; apply_all(); g_active = 0; dump_sum();
    } else sp_log("cmd: unknown or short: %s", tok[0]);
}

static DWORD WINAPI dbg_thread(LPVOID) {
    char path[MAX_PATH]; snprintf(path, sizeof path, "%s\\sp_cmd.txt", sp_dir());
    g_base = (uintptr_t)GetModuleHandleA(NULL);
    AddVectoredExceptionHandler(1, veh);
    sp_log("dbg: command channel ready (base %08lX)", (unsigned long)g_base);
    for (int tick = 0;; tick++) {
        Sleep(200);
        if (g_active && tick % 5 == 0) apply_all();         /* pick up new threads */
        HANDLE f = CreateFileA(path, GENERIC_READ | DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
        if (f == INVALID_HANDLE_VALUE) continue;
        char buf[4096]; DWORD got = 0; ReadFile(f, buf, sizeof buf - 1, &got, NULL); buf[got] = 0;
        CloseHandle(f); DeleteFileA(path);
        for (char *l = buf; *l; ) {      /* split by hand: cmd_line uses strtok itself */
            char *e = strchr(l, '\n'); char tmp[512];
            size_t n = e ? (size_t)(e - l) : strlen(l); if (n > 511) n = 511;
            memcpy(tmp, l, n); tmp[n] = 0; cmd_line(tmp);
            if (!e) break; l = e + 1;
        }
    }
}
extern "C" void sp_dbg_start(void) { CreateThread(NULL, 0, dbg_thread, NULL, 0, NULL); }

/* "trace N": log N frames of player state (called once per Present, on the game thread) */
extern "C" void sp_dbg_frame(void) {
    if (g_trace <= 0) return;
    g_trace--;
    uint8_t **h = (uint8_t **)(g_base + 0x131330); uint8_t *hp = IsBadReadPtr(h, 4) ? NULL : *h;
    uint8_t *p = (hp && !IsBadReadPtr(hp + 0x30, 4)) ? *(uint8_t **)(hp + 0x30) : NULL;
    if (!p || IsBadReadPtr(p, 0x300)) return;
    char out[300]; int o = sprintf(out, "TR %d x %.4f y %.4f vx %.4f vy %.4f | ", g_trace, *(float *)(p + 0x30), *(float *)(p + 0x34), *(float *)(p + 0x244), *(float *)(p + 0x248));
    static const int offs[] = { 0x134, 0x138, 0x13c, 0x1a0, 0x270, 0x274 };
    for (int i = 0; i < 6; i++) o += sprintf(out + o, "%x=%d ", offs[i], *(int *)(p + offs[i]));
    o += sprintf(out + o, "| ");
    for (int i = 0x1f0; i < 0x220; i++) o += sprintf(out + o, "%02X%s", p[i], (i & 3) == 3 ? " " : "");
    sp_log("%s", out);
}
#else
extern "C" void sp_dbg_start(void) {}
extern "C" void sp_dbg_frame(void) {}
#endif
