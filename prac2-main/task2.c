#include <stdio.h>
#include "lua.h"
#include "lauxlib.h"

int main(void)
{
    double a, b, c;
    lua_State *L;

    printf("Enter a b c: ");
    if (scanf("%lf %lf %lf", &a, &b, &c) != 3) {
        fprintf(stderr, "Expected three numbers\n");
        return 1;
    }

    L = luaL_newstate();
    if (L == NULL) {
        fprintf(stderr, "Cannot create Lua state\n");
        return 1;
    }

    // Сначала кладём на стек квадрат b.
    lua_pushnumber(L, b);
    lua_pushnumber(L, b);
    lua_arith(L, LUA_OPMUL);

    // Поверх квадрата вычисляем произведение 4ac.
    lua_pushnumber(L, 4);
    lua_pushnumber(L, a);
    lua_arith(L, LUA_OPMUL);
    lua_pushnumber(L, c);
    lua_arith(L, LUA_OPMUL);

    // Lua вычитает верхнее значение из предпоследнего.
    lua_arith(L, LUA_OPSUB);
    printf("D = %g\n", (double)lua_tonumber(L, -1));

    lua_close(L);
    return 0;
}
