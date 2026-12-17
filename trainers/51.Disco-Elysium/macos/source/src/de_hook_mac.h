/* Self-contained macOS inline detour engine (arm64 + x86_64) with PC-relative prologue relocation. */
#ifndef DE_HOOK_MAC_H
#define DE_HOOK_MAC_H

/* Installs a native inline detour at `target` -> `detour`, storing a callable
 * trampoline in `*orig_out` before modifying target bytes.
 * Returns 1 on success, 0 on failure (and sets `*err_out` if non-NULL). */
int de_hook_install(void *target, void *detour, void **orig_out, const char **err_out);

#endif /* DE_HOOK_MAC_H */
