#ifndef _LUAU_COMPAT_H_
#define _LUAU_COMPAT_H_

#include "lua.h"

#ifdef __cplusplus
extern "C" {
#endif

void luauDisableBuiltinPcall(lua_State *L);

char *luauCompile(const char *code, size_t code_len, size_t *bc_len);

#ifdef __cplusplus
}
#endif

#endif
