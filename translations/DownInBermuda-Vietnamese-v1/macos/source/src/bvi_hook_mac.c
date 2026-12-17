/*
 *  Self-contained macOS inline detour helper (arm64 + x86_64).
 *
 *  Uses mach_vm_remap(VM_FLAGS_OVERWRITE | VM_FLAGS_FIXED) from a prepared RX
 *  shadow copy so the target page is never left non-executable (falls back to
 *  mach_vm_protect RW|COPY -> RX only if remap fails).
 */
#include "bvi_hook_mac.h"

#include <libkern/OSCacheControl.h>
#include <mach/mach.h>
#include <mach/mach_vm.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#if defined(__x86_64__)
#include "hde/hde64.h"
#endif

static int patch_code_bytes(void *target, const void *bytes, size_t len, const char **err_out) {
    size_t ps = (size_t)getpagesize();
    mach_vm_address_t page = (mach_vm_address_t)((uintptr_t)target & ~(ps - 1));
    mach_vm_size_t span = ((uintptr_t)target + len > (uintptr_t)page + ps)
                          ? (mach_vm_size_t)(ps * 2)
                          : (mach_vm_size_t)ps;
    size_t off = (size_t)((uintptr_t)target - (uintptr_t)page);

    /* Primary path: atomic RX shadow page remap (preserves prior hooks on same page). */
    mach_vm_address_t tmp = 0;
    kern_return_t kr = mach_vm_allocate(mach_task_self(), &tmp, span, VM_FLAGS_ANYWHERE);
    if (kr == KERN_SUCCESS) {
        memcpy((void *)(uintptr_t)tmp, (const void *)(uintptr_t)page, (size_t)span);
        memcpy((uint8_t *)(uintptr_t)tmp + off, bytes, len);
        kr = mach_vm_protect(mach_task_self(), tmp, span, FALSE, VM_PROT_READ | VM_PROT_EXECUTE);
        if (kr == KERN_SUCCESS) {
            sys_icache_invalidate((void *)(uintptr_t)tmp, (size_t)span);
            vm_prot_t cur = 0, max = 0;
            mach_vm_address_t dst_page = page;
            kr = mach_vm_remap(mach_task_self(), &dst_page, span, 0,
                               VM_FLAGS_OVERWRITE | VM_FLAGS_FIXED,
                               mach_task_self(), tmp, FALSE, &cur, &max, VM_INHERIT_COPY);
        }
        mach_vm_deallocate(mach_task_self(), tmp, span);
        if (kr == KERN_SUCCESS) {
            sys_icache_invalidate(target, len);
            return 1;
        }
    }

    /* Fallback path: Copy-on-Write page protection flip. */
    kr = mach_vm_protect(mach_task_self(), page, span, FALSE,
                         VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY);
    if (kr != KERN_SUCCESS) {
        if (err_out) *err_out = "mach_vm_protect(RW|COPY) failed";
        return 0;
    }
    memcpy(target, bytes, len);
    kr = mach_vm_protect(mach_task_self(), page, span, FALSE,
                         VM_PROT_READ | VM_PROT_EXECUTE);
    if (kr != KERN_SUCCESS) {
        if (err_out) *err_out = "mach_vm_protect(RX) failed";
        return 0;
    }
    sys_icache_invalidate(target, len);
    return 1;
}

#if defined(__aarch64__)

static int is_pc_rel_arm64(uint32_t w) {
    if ((w & 0x1F000000u) == 0x10000000u) return 1; /* adr / adrp */
    if ((w & 0x7C000000u) == 0x14000000u) return 1; /* b / bl */
    if ((w & 0xFF000010u) == 0x54000000u) return 1; /* b.cond */
    if ((w & 0x7E000000u) == 0x34000000u) return 1; /* cbz / cbnz */
    if ((w & 0x7E000000u) == 0x36000000u) return 1; /* tbz / tbnz */
    if ((w & 0x3B000000u) == 0x18000000u) return 1; /* ldr / ldrsw / prfm literal */
    return 0;
}

int bvi_hook_install(void *target, void *detour, void **orig_out, const char **err_out) {
    if (!target || !detour || !orig_out) {
        if (err_out) *err_out = "invalid argument";
        return 0;
    }
    uint32_t orig[4];
    memcpy(orig, target, sizeof orig);
    for (int i = 0; i < 4; i++) {
        if (is_pc_rel_arm64(orig[i])) {
            if (err_out) *err_out = "PC-relative instruction in arm64 prologue";
            return 0;
        }
    }

    size_t ps = (size_t)getpagesize();
    void *tramp = mmap(NULL, ps, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (tramp == MAP_FAILED) {
        if (err_out) *err_out = "mmap trampoline failed";
        return 0;
    }

    uint32_t *tr = (uint32_t *)tramp;
    memcpy(tr, orig, 16);
    tr[4] = 0x58000050u; /* ldr x16, #8 */
    tr[5] = 0xd61f0200u; /* br x16 */
    uint64_t ret_addr = (uint64_t)((uintptr_t)target + 16);
    memcpy(&tr[6], &ret_addr, 8);

    if (mprotect(tramp, ps, PROT_READ | PROT_EXEC) != 0) {
        munmap(tramp, ps);
        if (err_out) *err_out = "mprotect trampoline failed";
        return 0;
    }
    sys_icache_invalidate(tramp, 32);

    /* Publish trampoline before modifying target bytes. */
    *orig_out = tramp;

    uint32_t patch[4];
    patch[0] = 0x58000050u; /* ldr x16, #8 */
    patch[1] = 0xd61f0200u; /* br x16 */
    uint64_t dst = (uint64_t)(uintptr_t)detour;
    memcpy(&patch[2], &dst, 8);

    if (!patch_code_bytes(target, patch, sizeof patch, err_out)) {
        *orig_out = NULL;
        munmap(tramp, ps);
        return 0;
    }
    return 1;
}

#elif defined(__x86_64__)

static int is_rel_branch_x64(const hde64s *hs) {
    if ((hs->flags & F_MODRM) && hs->modrm_mod == 0 && hs->modrm_rm == 5) return 1; /* RIP-rel */
    if (hs->opcode == 0xE8 || hs->opcode == 0xE9 || hs->opcode == 0xEB) return 1;
    if (hs->opcode >= 0x70 && hs->opcode <= 0x7F) return 1;
    if (hs->opcode >= 0xE0 && hs->opcode <= 0xE3) return 1;
    if (hs->opcode == 0x0F && hs->opcode2 >= 0x80 && hs->opcode2 <= 0x8F) return 1;
    return 0;
}

int bvi_hook_install(void *target, void *detour, void **orig_out, const char **err_out) {
    if (!target || !detour || !orig_out) {
        if (err_out) *err_out = "invalid argument";
        return 0;
    }

    uint8_t *src = (uint8_t *)target;
    size_t copied = 0;
    while (copied < 14) {
        hde64s hs;
        unsigned int ilen = hde64_disasm(src + copied, &hs);
        if (ilen == 0 || (hs.flags & F_ERROR)) {
            if (err_out) *err_out = "x86_64 decode error in prologue";
            return 0;
        }
        if (is_rel_branch_x64(&hs)) {
            if (err_out) *err_out = "RIP-relative instruction in x86_64 prologue";
            return 0;
        }
        if (copied + ilen > 32) {
            if (err_out) *err_out = "x86_64 prologue exceeds 32 bytes";
            return 0;
        }
        copied += ilen;
    }

    size_t ps = (size_t)getpagesize();
    void *tramp = mmap(NULL, ps, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (tramp == MAP_FAILED) {
        if (err_out) *err_out = "mmap trampoline failed";
        return 0;
    }

    uint8_t *tr = (uint8_t *)tramp;
    memcpy(tr, src, copied);
    tr[copied + 0] = 0xFF;
    tr[copied + 1] = 0x25;
    memset(tr + copied + 2, 0, 4);
    uint64_t ret_addr = (uint64_t)((uintptr_t)target + copied);
    memcpy(tr + copied + 6, &ret_addr, 8);

    if (mprotect(tramp, ps, PROT_READ | PROT_EXEC) != 0) {
        munmap(tramp, ps);
        if (err_out) *err_out = "mprotect trampoline failed";
        return 0;
    }

    *orig_out = tramp;

    uint8_t patch[32];
    memset(patch, 0x90, copied);
    patch[0] = 0xFF;
    patch[1] = 0x25;
    memset(patch + 2, 0, 4);
    uint64_t dst = (uint64_t)(uintptr_t)detour;
    memcpy(patch + 6, &dst, 8);

    if (!patch_code_bytes(target, patch, copied, err_out)) {
        *orig_out = NULL;
        munmap(tramp, ps);
        return 0;
    }
    return 1;
}

#else
#error "Unsupported architecture"
#endif
