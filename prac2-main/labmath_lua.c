#include <limits.h>
#include "lua.h"
#include "lauxlib.h"
#include "labmath.h"

static double *read_array(lua_State *L, int *count)
{
    size_t length;
    double *values;
    int i;

    luaL_checktype(L, 1, LUA_TTABLE);
    length = lua_rawlen(L, 1);
    luaL_argcheck(L, length <= INT_MAX && length <= SIZE_MAX / sizeof(double),
                  1, "table too long");
    *count = (int)length;

    // Lua сама освободит буфер, в том числе если при чтении возникнет ошибка.
    values = lua_newuserdatauv(L, length * sizeof(double), 0);
    for (i = 0; i < *count; i++) {
        lua_rawgeti(L, 1, i + 1);
        values[i] = luaL_checknumber(L, -1);
        lua_pop(L, 1);
    }
    return values;
}

static int lua_rnd(lua_State *L)
{
    lua_pushinteger(L, rnd());
    return 1;
}

static int lua_sum(lua_State *L)
{
    int count;
    const double *values = read_array(L, &count);

    lua_pushnumber(L, sum(values, count));
    return 1;
}

static int lua_rsqrt(lua_State *L)
{
    // У некоторых версий libm уже есть одноимённая функция rsqrt.
    lua_pushnumber(L, lab_rsqrt((float)luaL_checknumber(L, 1)));
    return 1;
}

static int lua_smooth(lua_State *L)
{
    double alpha = luaL_checknumber(L, 2);
    int count, i;
    double *values;

    luaL_argcheck(L, alpha >= 0.0 && alpha <= 1.0, 2, "alpha must be in [0, 1]");
    values = read_array(L, &count);
    smooth(values, count, alpha);

    lua_createtable(L, count, 0);
    for (i = 0; i < count; i++) {
        lua_pushnumber(L, values[i]);
        lua_rawseti(L, -2, i + 1);
    }
    return 1;
}

#ifdef _WIN32
__declspec(dllexport)
#endif
int luaopen_labmath_lua(lua_State *L)
{
    static const luaL_Reg functions[] = {
        {"rnd", lua_rnd},
        {"sum", lua_sum},
        {"rsqrt", lua_rsqrt},
        {"smooth", lua_smooth},
        {NULL, NULL}
    };

    luaL_newlib(L, functions);
    return 1;
}
