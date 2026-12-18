#include "tvi_mono.h"

#define TVI_DEF(ret, name, args) ret (*name) args = NULL;
TVI_MONO_FN_LIST(TVI_DEF)
#undef TVI_DEF
