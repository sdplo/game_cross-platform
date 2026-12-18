#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"

static SDL_Renderer *renderer;
static int running = 1;

static int set_color(lua_State *L)
{
    int r = (int)luaL_checkinteger(L, 1);
    int g = (int)luaL_checkinteger(L, 2);
    int b = (int)luaL_checkinteger(L, 3);

    SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    return 0;
}

static int clear(lua_State *L)
{
    (void)L;
    SDL_RenderClear(renderer);
    return 0;
}

static int rect(lua_State *L)
{
    SDL_Rect box;

    box.x = (int)luaL_checkinteger(L, 1);
    box.y = (int)luaL_checkinteger(L, 2);
    box.w = (int)luaL_checkinteger(L, 3);
    box.h = (int)luaL_checkinteger(L, 4);
    SDL_RenderFillRect(renderer, &box);
    return 0;
}

static int present(lua_State *L)
{
    (void)L;
    SDL_RenderPresent(renderer);
    return 0;
}

static int wait_ms(lua_State *L)
{
    lua_Integer ms = luaL_checkinteger(L, 1);

    luaL_argcheck(L, ms >= 0 && ms <= SDL_MAX_UINT32, 1,
                  "delay out of range");
    SDL_Delay((Uint32)ms);
    return 0;
}

static int poll_events(lua_State *L)
{
    SDL_Event event;

    // Забираем события SDL и обновляем состояние клавиатуры.
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            running = 0;
        }
    }

    lua_pushboolean(L, running);
    return 1;
}

static int key_pressed(lua_State *L)
{
    const char *name = luaL_checkstring(L, 1);
    SDL_Scancode code = SDL_GetScancodeFromName(name);
    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    luaL_argcheck(L, code != SDL_SCANCODE_UNKNOWN, 1, "unknown key");
    lua_pushboolean(L, keys[code] != 0);
    return 1;
}

int main(int argc, char **argv)
{
    SDL_Window *window = NULL;
    lua_State *L;
    int status;
    static const luaL_Reg functions[] = {
        {"color", set_color},
        {"clear", clear},
        {"rect", rect},
        {"present", present},
        {"pause", wait_ms},
        {"poll", poll_events},
        {"key", key_pressed},
        {NULL, NULL}
    };

    if (argc != 2) {
        fprintf(stderr, "Usage: sdl_lua script.lua\n");
        return 1;
    }

    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    if (SDL_CreateWindowAndRenderer(640, 480, 0, &window, &renderer) != 0) {
        fprintf(stderr, "SDL window: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetWindowTitle(window, argv[1]);

    L = luaL_newstate();
    if (L == NULL) {
        fprintf(stderr, "Cannot create Lua state\n");
        status = 1;
    } else {
        luaL_openlibs(L);
        luaL_newlib(L, functions);
        lua_setglobal(L, "sdl");
        status = luaL_dofile(L, argv[1]) != LUA_OK;
        if (status) {
            fprintf(stderr, "%s\n", lua_tostring(L, -1));
        }
        lua_close(L);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return status;
}
