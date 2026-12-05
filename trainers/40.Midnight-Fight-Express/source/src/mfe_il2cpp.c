/* Storage for the il2cpp entry points (resolved at run time, see mfe_trainer.c). */
#include "mfe_il2cpp.h"

#define MFE_DEF(ret, name, args) ret (*name) args = NULL;
MFE_IL2CPP_API(MFE_DEF)
#undef MFE_DEF
