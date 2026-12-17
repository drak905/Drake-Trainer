/* Tiny self-contained macOS inline detour helper (arm64 + x86_64). */
#ifndef BVI_HOOK_MAC_H
#define BVI_HOOK_MAC_H

/* Installs a native inline detour at `target` -> `detour`, storing the callable
 * trampoline in `*orig_out` before modifying target bytes.
 * Returns 1 on success, 0 on failure (and sets `*err_out` if non-NULL). */
int bvi_hook_install(void *target, void *detour, void **orig_out, const char **err_out);

#endif /* BVI_HOOK_MAC_H */
