/*
 *  Self-contained macOS inline detour engine (arm64 + x86_64) with prologue relocation.
 *
 *  - Uses atomic mach_vm_remap(VM_FLAGS_OVERWRITE | VM_FLAGS_FIXED) from a prepared RX
 *    shadow copy so target pages are never left non-executable and sibling hooks stay intact.
 *  - On arm64, relocates ADRP, ADR, B, BL, B.cond, CBZ/CBNZ, TBZ/TBNZ, and literal LDR.
 *  - On x86_64, allocates near target when RIP-relative/rel32 instructions appear and relocates them.
 */
#include "de_hook_mac.h"

#include <dlfcn.h>
#include <libkern/OSCacheControl.h>
#include <mach-o/loader.h>
#include <mach/mach.h>
#include <mach/mach_vm.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#if defined(__x86_64__)
#include "hde/hde64.h"
#endif

static size_t macho_func_room(const void *target) {
    Dl_info info;
    if (!target || !dladdr(target, &info) || !info.dli_fbase) return 0;
    const struct mach_header_64 *mh = (const struct mach_header_64 *)info.dli_fbase;
    if (mh->magic != MH_MAGIC_64) return 0;

    uint64_t text_vmaddr = 0, text_vmsize = 0;
    uint64_t linkedit_vmaddr = 0, linkedit_fileoff = 0, linkedit_vmsize = 0;
    uint32_t fs_dataoff = 0, fs_datasize = 0;
    int has_text = 0, has_linkedit = 0, has_fs = 0;

    const uint8_t *lc = (const uint8_t *)(mh + 1);
    const uint8_t *lc_end = lc + mh->sizeofcmds;
    for (uint32_t i = 0; i < mh->ncmds && lc + sizeof(struct load_command) <= lc_end; i++) {
        const struct load_command *cmd = (const struct load_command *)lc;
        if (cmd->cmdsize < sizeof(struct load_command) || lc + cmd->cmdsize > lc_end) break;
        if (cmd->cmd == LC_SEGMENT_64 && cmd->cmdsize >= sizeof(struct segment_command_64)) {
            const struct segment_command_64 *seg = (const struct segment_command_64 *)lc;
            if (strncmp(seg->segname, SEG_TEXT, 16) == 0) {
                text_vmaddr = seg->vmaddr;
                text_vmsize = seg->vmsize;
                has_text = 1;
            } else if (strncmp(seg->segname, SEG_LINKEDIT, 16) == 0) {
                linkedit_vmaddr = seg->vmaddr;
                linkedit_fileoff = seg->fileoff;
                linkedit_vmsize = seg->vmsize;
                has_linkedit = 1;
            }
        } else if (cmd->cmd == LC_FUNCTION_STARTS && cmd->cmdsize >= sizeof(struct linkedit_data_command)) {
            const struct linkedit_data_command *ld = (const struct linkedit_data_command *)lc;
            fs_dataoff = ld->dataoff;
            fs_datasize = ld->datasize;
            has_fs = 1;
        }
        lc += cmd->cmdsize;
    }

    if (!has_text || !has_linkedit || !has_fs || fs_datasize == 0) return 0;
    if (fs_dataoff < linkedit_fileoff) return 0;
    uint64_t fs_rel = (uint64_t)fs_dataoff - linkedit_fileoff;
    if (fs_rel + (uint64_t)fs_datasize > linkedit_vmsize) return 0;
    if ((uintptr_t)target < (uintptr_t)mh || (uintptr_t)target >= (uintptr_t)mh + (uintptr_t)text_vmsize) return 0;

    const uint8_t *p = (const uint8_t *)((uintptr_t)mh + (uintptr_t)(linkedit_vmaddr - text_vmaddr) + (uintptr_t)fs_rel);
    const uint8_t *end = p + fs_datasize;
    uint64_t target_rel = (uint64_t)((uintptr_t)target - (uintptr_t)mh);
    uint64_t cur = 0;

    while (p < end) {
        uint64_t delta = 0;
        unsigned shift = 0;
        int ok = 0;
        while (p < end) {
            uint8_t b = *p++;
            if (shift < 64) delta |= (uint64_t)(b & 0x7Fu) << shift;
            if ((b & 0x80u) == 0) {
                ok = 1;
                break;
            }
            shift += 7;
            if (shift >= 64) break;
        }
        if (!ok || delta == 0) break;
        cur += delta;
        if (cur > target_rel) return (size_t)(cur - target_rel);
    }

    return (size_t)(text_vmsize - target_rel);
}

static int patch_code_bytes(void *target, const void *bytes, size_t len, const char **err_out) {
    size_t ps = (size_t)getpagesize();
    mach_vm_address_t page = (mach_vm_address_t)((uintptr_t)target & ~(ps - 1));
    mach_vm_size_t span = ((uintptr_t)target + len > (uintptr_t)page + ps)
                          ? (mach_vm_size_t)(ps * 2)
                          : (mach_vm_size_t)ps;
    size_t off = (size_t)((uintptr_t)target - (uintptr_t)page);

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

static int64_t sign_ext(uint64_t val, int bits) {
    uint64_t mask = 1ULL << (bits - 1);
    return (int64_t)((val ^ mask) - mask);
}

static uint32_t enc_ldr_x_lit(uint32_t rt, int32_t byte_off) {
    int32_t imm19 = (byte_off / 4) & 0x7FFFF;
    return 0x58000000u | ((uint32_t)imm19 << 5) | (rt & 0x1Fu);
}

int de_hook_install(void *target, void *detour, void **orig_out, const char **err_out) {
    if (!target || !detour || !orig_out) {
        if (err_out) *err_out = "invalid argument";
        return 0;
    }

    uint32_t orig[4];
    memcpy(orig, target, sizeof orig);
    uintptr_t orig_base = (uintptr_t)target;

    size_t fsz = macho_func_room(target);
    if (fsz > 0 && fsz < 16u) {
        if (err_out) *err_out = "target function shorter than 16-byte arm64 patch";
        return 0;
    }
    for (int i = 0; i < 3; i++) {
        uint32_t w = orig[i];
        uint64_t pc = (uint64_t)(orig_base + (size_t)i * 4u);
        int is_term = 0;
        if ((w & 0xFFFFFC1Fu) == 0xD65F0000u ||     /* RET */
            w == 0xD65F0BFFu || w == 0xD65F0FFFu || /* RETAA / RETAB */
            (w & 0xFFFFFC1Fu) == 0xD61F0000u ||     /* BR Xn */
            (w & 0xFFE0001Fu) == 0xD4200000u ||     /* BRK */
            (w & 0xFFFF0000u) == 0x00000000u) {     /* UDF */
            is_term = 1;
        } else if ((w & 0xFC000000u) == 0x14000000u) { /* B imm26 */
            uint64_t dst = pc + (uint64_t)(sign_ext(w & 0x03FFFFFFu, 26) * 4);
            if (dst < orig_base || dst >= orig_base + 16u) is_term = 1;
        }
        if (is_term) {
            if (err_out) *err_out = "target function ends within 16-byte arm64 patch";
            return 0;
        }
    }

    /* Two-pass emission: max ~24 code words + 10 64-bit literals fits in 1 page easily. */
    uint32_t code[32];
    uint64_t lits[16];
    int n_lits = 0;

    enum { KIND_RAW, KIND_LIT_REG, KIND_BRANCH, KIND_COND_BR, KIND_INT_BR };
    struct {
        int kind;
        int start_word;
        int n_words;
        uint32_t orig_w;
        uint64_t pc_val;
        int64_t simm;
        int int_target_idx;
        int lit_idx;
        uint32_t extra_w;
    } plan[4];

    int wpos = 0;
    for (int i = 0; i < 4; i++) {
        uint32_t w = orig[i];
        uint64_t pc = (uint64_t)(orig_base + (size_t)i * 4u);
        plan[i].start_word = wpos;
        plan[i].orig_w = w;
        plan[i].pc_val = pc;
        plan[i].lit_idx = -1;
        plan[i].int_target_idx = -1;

        if ((w & 0x1F000000u) == 0x10000000u) {
            /* ADR / ADRP */
            uint32_t is_adrp = (w >> 31) & 1u;
            uint32_t immlo = (w >> 29) & 3u;
            uint32_t immhi = (w >> 5) & 0x7FFFFu;
            int64_t simm = sign_ext(((uint64_t)immhi << 2) | immlo, 21);
            uint64_t val = is_adrp ? ((pc & ~0xFFFULL) + ((uint64_t)simm << 12))
                                   : (pc + (uint64_t)simm);
            uint32_t rd = w & 0x1Fu;
            if (rd == 31u) {
                if (err_out) *err_out = "arm64 ADR/ADRP into x31 unsupported";
                return 0;
            }
            int li = n_lits++;
            lits[li] = val;
            plan[i].kind = KIND_LIT_REG;
            plan[i].lit_idx = li;
            plan[i].extra_w = rd;
            plan[i].n_words = 1;
        } else if ((w & 0x7C000000u) == 0x14000000u) {
            /* B / BL imm26 */
            int is_bl = (int)((w >> 31) & 1u);
            int64_t simm = sign_ext(w & 0x03FFFFFFu, 26) * 4;
            uint64_t dst = pc + (uint64_t)simm;
            if (!is_bl && dst >= orig_base && dst < orig_base + 16 && (dst & 3u) == 0) {
                plan[i].kind = KIND_INT_BR;
                plan[i].int_target_idx = (int)((dst - orig_base) / 4u);
                plan[i].n_words = 1;
            } else {
                int li = n_lits++;
                lits[li] = dst;
                plan[i].kind = KIND_BRANCH;
                plan[i].lit_idx = li;
                plan[i].extra_w = is_bl ? 0xD63F0200u /* blr x16 */ : 0xD61F0200u /* br x16 */;
                plan[i].n_words = 2;
            }
        } else if ((w & 0x3B000000u) == 0x18000000u) {
            /* LDR literal / PRFM literal */
            int64_t simm = sign_ext((w >> 5) & 0x7FFFFu, 19) * 4;
            uint64_t dst = pc + (uint64_t)simm;
            uint32_t rt = w & 0x1Fu;
            uint32_t vbit = (w >> 26) & 1u;
            uint32_t opc = (w >> 30) & 3u;
            if (vbit == 0 && opc == 3u) {
                /* PRFM literal -> NOP */
                plan[i].kind = KIND_RAW;
                plan[i].orig_w = 0xD503201Fu;
                plan[i].n_words = 1;
            } else {
                uint32_t ld_insn = 0;
                if (vbit == 0 && opc == 0u) ld_insn = 0xB9400200u | rt;      /* ldr Wt, [x16] */
                else if (vbit == 0 && opc == 1u) ld_insn = 0xF9400200u | rt; /* ldr Xt, [x16] */
                else if (vbit == 0 && opc == 2u) ld_insn = 0xB9800200u | rt; /* ldrsw Xt, [x16] */
                else if (vbit == 1 && opc == 0u) ld_insn = 0xBD400200u | rt; /* ldr St, [x16] */
                else if (vbit == 1 && opc == 1u) ld_insn = 0xFD400200u | rt; /* ldr Dt, [x16] */
                else if (vbit == 1 && opc == 2u) ld_insn = 0x3DC00200u | rt; /* ldr Qt, [x16] */
                else {
                    if (err_out) *err_out = "unsupported arm64 literal load";
                    return 0;
                }
                int li = n_lits++;
                lits[li] = dst;
                plan[i].kind = KIND_BRANCH; /* Reuse: ldr x16, #lit; extra_w */
                plan[i].lit_idx = li;
                plan[i].extra_w = ld_insn;
                plan[i].n_words = 2;
            }
        } else if ((w & 0xFF000010u) == 0x54000000u ||
                   (w & 0x7E000000u) == 0x34000000u ||
                   (w & 0x7E000000u) == 0x36000000u) {
            /* B.cond / CBZ / CBNZ / TBZ / TBNZ */
            uint64_t dst = 0;
            uint32_t inv_mask = 0;
            if ((w & 0xFF000010u) == 0x54000000u) {
                if ((w & 0xEu) == 0xEu) {
                    if (err_out) *err_out = "arm64 B.AL/B.NV in prologue unsupported";
                    return 0;
                }
                dst = pc + (uint64_t)(sign_ext((w >> 5) & 0x7FFFFu, 19) * 4);
                inv_mask = (w & 0xFF00001Fu) ^ 1u;
            } else if ((w & 0x7E000000u) == 0x34000000u) {
                dst = pc + (uint64_t)(sign_ext((w >> 5) & 0x7FFFFu, 19) * 4);
                inv_mask = (w & 0xFF00001Fu) ^ (1u << 24);
            } else {
                dst = pc + (uint64_t)(sign_ext((w >> 5) & 0x3FFFu, 14) * 4);
                inv_mask = (w & 0xFFF8001Fu) ^ (1u << 24);
            }
            if (dst >= orig_base && dst < orig_base + 16 && (dst & 3u) == 0) {
                plan[i].kind = KIND_INT_BR;
                plan[i].int_target_idx = (int)((dst - orig_base) / 4u);
                plan[i].n_words = 1;
            } else {
                int li = n_lits++;
                lits[li] = dst;
                plan[i].kind = KIND_COND_BR;
                plan[i].lit_idx = li;
                plan[i].extra_w = inv_mask | (3u << 5); /* invert cond over 2 insns (+12 bytes) */
                plan[i].n_words = 3;
            }
        } else {
            plan[i].kind = KIND_RAW;
            plan[i].n_words = 1;
        }
        wpos += plan[i].n_words;
    }

    int ret_word = wpos;
    int ret_lit = n_lits++;
    lits[ret_lit] = (uint64_t)(orig_base + 16u);
    wpos += 2; /* ldr x16, #lit; br x16 */

    /* Align literal pool to 8 bytes */
    if (wpos & 1) code[wpos++] = 0xD503201Fu; /* NOP */
    int lit_pool_word = wpos;

    for (int i = 0; i < 4; i++) {
        int s = plan[i].start_word;
        if (plan[i].kind == KIND_RAW) {
            code[s] = plan[i].orig_w;
        } else if (plan[i].kind == KIND_LIT_REG) {
            int lword = lit_pool_word + plan[i].lit_idx * 2;
            code[s] = enc_ldr_x_lit(plan[i].extra_w, (lword - s) * 4);
        } else if (plan[i].kind == KIND_BRANCH) {
            int lword = lit_pool_word + plan[i].lit_idx * 2;
            code[s]     = enc_ldr_x_lit(16u, (lword - s) * 4);
            code[s + 1] = plan[i].extra_w;
        } else if (plan[i].kind == KIND_COND_BR) {
            int lword = lit_pool_word + plan[i].lit_idx * 2;
            code[s]     = plan[i].extra_w;
            code[s + 1] = enc_ldr_x_lit(16u, (lword - (s + 1)) * 4);
            code[s + 2] = 0xD61F0200u; /* br x16 */
        } else if (plan[i].kind == KIND_INT_BR) {
            int dw = (plan[i].int_target_idx == 4) ? ret_word : plan[plan[i].int_target_idx].start_word;
            int delta = dw - s;
            uint32_t ow = plan[i].orig_w;
            if ((ow & 0x7C000000u) == 0x14000000u) {
                code[s] = (ow & 0xFC000000u) | ((uint32_t)delta & 0x03FFFFFFu);
            } else if ((ow & 0x7E000000u) == 0x36000000u) {
                code[s] = (ow & 0xFFF8001Fu) | (((uint32_t)delta & 0x3FFFu) << 5);
            } else {
                code[s] = (ow & 0xFF00001Fu) | (((uint32_t)delta & 0x7FFFFu) << 5);
            }
        }
    }

    code[ret_word]     = enc_ldr_x_lit(16u, (lit_pool_word + ret_lit * 2 - ret_word) * 4);
    code[ret_word + 1] = 0xD61F0200u; /* br x16 */

    size_t ps = (size_t)getpagesize();
    void *tramp = mmap(NULL, ps, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (tramp == MAP_FAILED) {
        if (err_out) *err_out = "mmap trampoline failed";
        return 0;
    }

    memcpy(tramp, code, (size_t)lit_pool_word * sizeof(uint32_t));
    memcpy((uint8_t *)tramp + (size_t)lit_pool_word * sizeof(uint32_t), lits, (size_t)n_lits * sizeof(uint64_t));

    if (mprotect(tramp, ps, PROT_READ | PROT_EXEC) != 0) {
        munmap(tramp, ps);
        if (err_out) *err_out = "mprotect trampoline failed";
        return 0;
    }
    sys_icache_invalidate(tramp, (size_t)lit_pool_word * 4u + (size_t)n_lits * 8u);

    *orig_out = tramp;

    uint32_t patch[4];
    patch[0] = 0x58000050u; /* ldr x16, #8 */
    patch[1] = 0xD61F0200u; /* br x16 */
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

static void *alloc_near_x64(uintptr_t target, size_t size) {
    /* Try 64KB-aligned slots around target within +-1.5GB so 32-bit RIP displacements reach. */
    const uintptr_t step = 0x100000ULL; /* 1 MB steps */
    const uintptr_t max_off = 0x60000000ULL;
    for (uintptr_t off = step; off < max_off; off += step) {
        for (int dir = -1; dir <= 1; dir += 2) {
            if (dir < 0 && target <= off + 0x100000ULL) continue;
            mach_vm_address_t cand = (mach_vm_address_t)((dir < 0 ? (target - off) : (target + off)) & ~0xFFFFULL);
            if (mach_vm_allocate(mach_task_self(), &cand, (mach_vm_size_t)size, VM_FLAGS_FIXED) == KERN_SUCCESS)
                return (void *)(uintptr_t)cand;
        }
    }
    return NULL;
}

int de_hook_install(void *target, void *detour, void **orig_out, const char **err_out) {
    if (!target || !detour || !orig_out) {
        if (err_out) *err_out = "invalid argument";
        return 0;
    }

    uint8_t *src = (uint8_t *)target;
    size_t fsz = macho_func_room(target);
    size_t copied = 0;
    int has_rip_rel = 0;
    hde64s insns[16];
    size_t offs[16];
    int n_insns = 0;

    while (copied < 14) {
        if (n_insns >= 16) {
            if (err_out) *err_out = "x86_64 prologue too many instructions";
            return 0;
        }
        hde64s *hs = &insns[n_insns];
        unsigned int ilen = hde64_disasm(src + copied, hs);
        if (ilen == 0 || (hs->flags & F_ERROR)) {
            if (err_out) *err_out = "x86_64 decode error in prologue";
            return 0;
        }
        if (fsz > 0 && copied + ilen > fsz) {
            if (err_out) *err_out = "target function shorter than x86_64 patch";
            return 0;
        }
        if (copied + ilen < 14 &&
            (hs->opcode == 0xC3 || hs->opcode == 0xC2 || hs->opcode == 0xCC ||
             (hs->opcode == 0x0F && hs->opcode2 == 0x0B) ||
             hs->opcode == 0xE9 || hs->opcode == 0xEB ||
             (hs->opcode == 0xFF && (hs->flags & F_MODRM) && hs->modrm_reg == 4))) {
            if (err_out) *err_out = "x86_64 function ends within 14-byte patch";
            return 0;
        }
        if ((hs->flags & F_MODRM) && hs->modrm_mod == 0 && hs->modrm_rm == 5) {
            has_rip_rel = 1;
        } else if (hs->opcode == 0xE8 || hs->opcode == 0xE9 || hs->opcode == 0xEB ||
                   (hs->opcode >= 0x70 && hs->opcode <= 0x7F) ||
                   (hs->opcode >= 0xE0 && hs->opcode <= 0xE3) ||
                   (hs->opcode == 0x0F && hs->opcode2 >= 0x80 && hs->opcode2 <= 0x8F)) {
            if (hs->opcode == 0xEB || (hs->opcode >= 0x70 && hs->opcode <= 0x7F) ||
                (hs->opcode >= 0xE0 && hs->opcode <= 0xE3)) {
                if (err_out) *err_out = "short branch in x86_64 prologue";
                return 0;
            }
            has_rip_rel = 1;
        }
        if (copied + ilen > 32) {
            if (err_out) *err_out = "x86_64 prologue exceeds 32 bytes";
            return 0;
        }
        offs[n_insns++] = copied;
        copied += ilen;
    }

    size_t ps = (size_t)getpagesize();
    void *tramp = NULL;
    int near_alloc = 0;
    if (has_rip_rel) {
        tramp = alloc_near_x64((uintptr_t)target, ps);
        if (!tramp) {
            if (err_out) *err_out = "near alloc failed for RIP-relative prologue";
            return 0;
        }
        near_alloc = 1;
    } else {
        tramp = mmap(NULL, ps, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
        if (tramp == MAP_FAILED) {
            if (err_out) *err_out = "mmap trampoline failed";
            return 0;
        }
    }

    uint8_t *tr = (uint8_t *)tramp;
    memcpy(tr, src, copied);

    if (has_rip_rel) {
        for (int i = 0; i < n_insns; i++) {
            const hde64s *hs = &insns[i];
            size_t o = offs[i];
            if ((hs->flags & F_MODRM) && hs->modrm_mod == 0 && hs->modrm_rm == 5) {
                int32_t old_disp = (int32_t)hs->disp.disp32;
                intptr_t abs_target = (intptr_t)(src + o + hs->len) + old_disp;
                intptr_t new_disp = abs_target - (intptr_t)(tr + o + hs->len);
                if (new_disp < INT32_MIN || new_disp > INT32_MAX) {
                    mach_vm_deallocate(mach_task_self(), (mach_vm_address_t)(uintptr_t)tramp, ps);
                    if (err_out) *err_out = "RIP-relative disp out of range";
                    return 0;
                }
                uint32_t d32 = (uint32_t)(int32_t)new_disp;
                /* disp32 sits immediately before any immediate bytes at end of instruction */
                size_t imm_bytes = 0;
                if (hs->flags & F_IMM8) imm_bytes = 1;
                else if (hs->flags & F_IMM16) imm_bytes = 2;
                else if (hs->flags & F_IMM32) imm_bytes = 4;
                else if (hs->flags & F_IMM64) imm_bytes = 8;
                memcpy(tr + o + hs->len - imm_bytes - 4, &d32, 4);
            } else if (hs->opcode == 0xE8 || hs->opcode == 0xE9 ||
                       (hs->opcode == 0x0F && hs->opcode2 >= 0x80 && hs->opcode2 <= 0x8F)) {
                int32_t old_disp = (int32_t)hs->imm.imm32;
                intptr_t abs_target = (intptr_t)(src + o + hs->len) + old_disp;
                intptr_t new_disp = abs_target - (intptr_t)(tr + o + hs->len);
                if (new_disp < INT32_MIN || new_disp > INT32_MAX) {
                    mach_vm_deallocate(mach_task_self(), (mach_vm_address_t)(uintptr_t)tramp, ps);
                    if (err_out) *err_out = "rel32 branch out of range";
                    return 0;
                }
                uint32_t d32 = (uint32_t)(int32_t)new_disp;
                memcpy(tr + o + hs->len - 4, &d32, 4);
            }
        }
    }

    tr[copied + 0] = 0xFF;
    tr[copied + 1] = 0x25;
    memset(tr + copied + 2, 0, 4);
    uint64_t ret_addr = (uint64_t)((uintptr_t)target + copied);
    memcpy(tr + copied + 6, &ret_addr, 8);

    if (mprotect(tramp, ps, PROT_READ | PROT_EXEC) != 0) {
        if (near_alloc) mach_vm_deallocate(mach_task_self(), (mach_vm_address_t)(uintptr_t)tramp, ps);
        else munmap(tramp, ps);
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
        if (near_alloc) mach_vm_deallocate(mach_task_self(), (mach_vm_address_t)(uintptr_t)tramp, ps);
        else munmap(tramp, ps);
        return 0;
    }
    return 1;
}

#else
#error "Unsupported architecture"
#endif
