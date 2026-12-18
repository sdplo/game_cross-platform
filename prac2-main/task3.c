#include <stdio.h>
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"
#include "rnd.h"

static int rnd(lua_State *L)
{
    lua_pushinteger(L, (lua_Integer)next_rnd());
    return 1;
}

int main(void)
{
    lua_State *L = luaL_newstate();

    if (L == NULL) {
        fprintf(stderr, "Cannot create Lua state\n");
        return 1;
    }

    luaL_openlibs(L);
    // Теперь в скрипте можно вызвать rnd().
    lua_register(L, "rnd", rnd);
    if (luaL_dofile(L, "check_rnd.lua") != LUA_OK) {
        fprintf(stderr, "%s\n", lua_tostring(L, -1));
        lua_close(L);
        return 1;
    }

    lua_close(L);
    return 0;
}
