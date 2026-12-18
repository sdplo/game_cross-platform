#include <stdio.h>
#include "lua.h"
#include "lauxlib.h"
#include "lualib.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#endif

static int next_file(lua_State *L)
{
    // У итератора есть своя таблица имён и номер последнего файла.
    lua_Integer index = lua_tointeger(L, lua_upvalueindex(2)) + 1;

    lua_rawgeti(L, lua_upvalueindex(1), index);
    if (lua_isnil(L, -1)) {
        return 0;
    }

    lua_pushinteger(L, index);
    lua_replace(L, lua_upvalueindex(2));
    return 1;
}

static int files(lua_State *L)
{
    const char *path = luaL_checkstring(L, 1);
    lua_Integer count = 0;
    int names;
#ifdef _WIN32
    WIN32_FIND_DATAA entry;
    HANDLE search;
    DWORD error;
#else
    DIR *dir;
    struct dirent *entry;
    struct stat info;
    const char *full_path;
    int error;
#endif

    lua_newtable(L);
    names = lua_gettop(L);

    // Собираем имена сразу и закрываем папку до начала цикла Lua.
#ifdef _WIN32
    search = FindFirstFileA(lua_pushfstring(L, "%s\\*", path), &entry);
    error = GetLastError();
    lua_pop(L, 1);
    if (search == INVALID_HANDLE_VALUE) {
        if (error != ERROR_FILE_NOT_FOUND) {
            return luaL_error(L, "cannot open directory '%s'", path);
        }
    } else {
        do {
            if (!(entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                lua_pushstring(L, entry.cFileName);
                lua_rawseti(L, names, ++count);
            }
        } while (FindNextFileA(search, &entry));
        error = GetLastError();
        FindClose(search);
        if (error != ERROR_NO_MORE_FILES) {
            return luaL_error(L, "cannot read directory '%s'", path);
        }
    }
#else
    dir = opendir(path);
    if (dir == NULL) {
        return luaL_error(L, "cannot open directory '%s'", path);
    }

    for (;;) {
        errno = 0;
        entry = readdir(dir);
        if (entry == NULL) {
            break;
        }
        full_path = lua_pushfstring(L, "%s/%s", path, entry->d_name);
        if (stat(full_path, &info) == 0 && S_ISREG(info.st_mode)) {
            lua_pushstring(L, entry->d_name);
            lua_rawseti(L, names, ++count);
        }
        lua_pop(L, 1);
    }
    error = errno;
    closedir(dir);
    if (error != 0) {
        return luaL_error(L, "cannot read directory '%s'", path);
    }
#endif

    lua_pushinteger(L, 0);
    lua_pushcclosure(L, next_file, 2);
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
    lua_register(L, "files", files);
    if (luaL_dofile(L, "check_files.lua") != LUA_OK) {
        fprintf(stderr, "%s\n", lua_tostring(L, -1));
        lua_close(L);
        return 1;
    }

    lua_close(L);
    return 0;
}
