#include <stdio.h>
#include "lua.h"
#include "lauxlib.h"
#include "rnd.h"

static int rnd(lua_State *L)
{
    lua_pushinteger(L, (lua_Integer)next_rnd());
    return 1;
}

static int hex(lua_State *L)
{
    lua_Integer number = luaL_checkinteger(L, 1);
    lua_Unsigned magnitude = (lua_Unsigned)number;
    char result[32];

    if (number < 0) {
        // Беззнаковое вычитание работает и для самого малого целого.
        magnitude = 0 - magnitude;
        snprintf(result, sizeof result, "-0x%llx", (unsigned long long)magnitude);
    } else {
        snprintf(result, sizeof result, "0x%llx", (unsigned long long)magnitude);
    }

    lua_pushstring(L, result);
    return 1;
}

static int sum(lua_State *L)
{
    size_t i, length;

    luaL_checktype(L, 1, LUA_TTABLE);
    length = lua_rawlen(L, 1);
    if (lua_isnoneornil(L, 2)) {
        lua_pushinteger(L, 0);
    } else {
        luaL_checktype(L, 2, LUA_TNUMBER);
        lua_pushvalue(L, 2);
    }

    // На вершине стека лежит текущая сумма.
    for (i = 1; i <= length; i++) {
        lua_rawgeti(L, 1, (lua_Integer)i);
        if (lua_type(L, -1) != LUA_TNUMBER) {
            return luaL_error(L, "sum expects a sequence of numbers");
        }
        lua_arith(L, LUA_OPADD);
    }

    return 1;
}

#ifdef _WIN32
__declspec(dllexport)
#endif
int luaopen_utils(lua_State *L)
{
    static const luaL_Reg functions[] = {
        {"rnd", rnd},
        {"hex", hex},
        {"sum", sum},
        {NULL, NULL}
    };

    luaL_newlib(L, functions);
    return 1;
}
