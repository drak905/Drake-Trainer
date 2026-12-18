#ifndef AVI_HOOK_MAC_H
#define AVI_HOOK_MAC_H

int avi_hook_install(void *target, void *detour, void **orig_out, const char **err_out);

#endif /* AVI_HOOK_MAC_H */
