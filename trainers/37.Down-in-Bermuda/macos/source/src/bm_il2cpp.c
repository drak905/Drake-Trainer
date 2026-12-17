/* Storage for the il2cpp entry points (resolved at run time, see bm_trainer.c). */
#include "bm_il2cpp.h"

#define BM_DEF(ret, name, args) ret (*name) args = NULL;
BM_IL2CPP_API(BM_DEF)
#undef BM_DEF
