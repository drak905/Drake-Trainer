/* Storage for Mono runtime entry points (resolved at run time from libmonobdwgc-2.0.dylib.orig). */
#include "tm_mono.h"

#define TM_DEF(ret, name, args) ret (*name) args = NULL;
TM_MONO_API(TM_DEF)
#undef TM_DEF

MonoObject *(*orig_mono_runtime_invoke)(MonoMethod *method, void *obj, void **params, MonoObject **exc) = NULL;
