cmake_minimum_required(VERSION 3.16)
project(lua_lab C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(LUA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lua-5.4.9/src")
if(NOT EXISTS "${LUA_DIR}/lua.h")
    message(FATAL_ERROR "Extract lua-5.4.9.tar.gz next to CMakeLists.txt")
endif()

# Собираем библиотеку без консольных программ Lua.
file(GLOB LUA_SOURCES "${LUA_DIR}/*.c")
list(REMOVE_ITEM LUA_SOURCES "${LUA_DIR}/lua.c" "${LUA_DIR}/luac.c")
add_library(liblua STATIC ${LUA_SOURCES})
set_target_properties(liblua PROPERTIES OUTPUT_NAME lua POSITION_INDEPENDENT_CODE ON)
target_include_directories(liblua PUBLIC "${LUA_DIR}")
if(UNIX)
    target_compile_definitions(liblua PRIVATE LUA_USE_POSIX LUA_USE_DLOPEN)
    target_link_libraries(liblua PUBLIC m ${CMAKE_DL_LIBS})
endif()

add_executable(task1 task1.c)
add_executable(task2 task2.c)
add_executable(task3 task3.c)
target_link_libraries(task1 PRIVATE liblua)
target_link_libraries(task2 PRIVATE liblua)
target_link_libraries(task3 PRIVATE liblua)

# Интерпретатор для запуска тестовых скриптов.
add_executable(lua_lab_cli "${LUA_DIR}/lua.c")
target_link_libraries(lua_lab_cli PRIVATE liblua)

# require("utils") ищет utils.so или utils.dll.
add_library(utils MODULE utils.c)
set_target_properties(utils PROPERTIES PREFIX "")
target_link_libraries(utils PRIVATE liblua)

add_executable(task7 task7.c)
target_link_libraries(task7 PRIVATE liblua)

# Для задач 8–9 нужен установленный SDL2.
option(BUILD_SDL_TASKS "Build tasks 8 and 9 with SDL2" OFF)
if(BUILD_SDL_TASKS)
    find_package(SDL2 REQUIRED CONFIG)
    add_executable(sdl_lua sdl_lua.c)
    target_link_libraries(sdl_lua PRIVATE liblua SDL2::SDL2)
endif()

add_library(labmath SHARED labmath.c)
target_compile_definitions(labmath PRIVATE LABMATH_BUILD)
if(WIN32)
    set_target_properties(labmath PROPERTIES PREFIX "")
else()
    target_link_libraries(labmath PRIVATE m)
endif()

add_library(labmath_lua MODULE labmath_lua.c)
set_target_properties(labmath_lua PROPERTIES PREFIX "")
target_link_libraries(labmath_lua PRIVATE liblua labmath)
