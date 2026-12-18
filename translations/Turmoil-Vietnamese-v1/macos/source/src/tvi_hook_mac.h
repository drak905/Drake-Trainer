#ifndef TVI_HOOK_MAC_H
#define TVI_HOOK_MAC_H

int tvi_hook_install(void *target, void *detour, void **orig_out, const char **err_out);

#endif /* TVI_HOOK_MAC_H */
