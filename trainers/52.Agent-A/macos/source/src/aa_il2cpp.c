/* Storage for the il2cpp entry points (resolved at run time in aa_trainer_mac.c). */
#include "aa_il2cpp.h"

#define AA_DEF(ret, name, args) ret (*name) args = NULL;
AA_IL2CPP_API(AA_DEF)
#undef AA_DEF
