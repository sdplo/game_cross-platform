#include <stdio.h>
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"

int main(void)
{
    lua_State *L = luaL_newstate();

    if (L == NULL) {
        fprintf(stderr, "Cannot create Lua state\n");
        return 1;
    }

    // Открываем стандартные библиотеки, чтобы скрипт мог вызвать print.
    luaL_openlibs(L);
    if (luaL_dofile(L, "hello.lua") != LUA_OK) {
        fprintf(stderr, "%s\n", lua_tostring(L, -1));
        lua_close(L);
        return 1;
    }

    lua_close(L);
    return 0;
}
