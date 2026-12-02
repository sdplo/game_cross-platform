cmake_minimum_required(VERSION 3.18)
project(retro_snake LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Werror)
endif()

add_library(retro_vm STATIC src/vm/vm.c)
target_include_directories(retro_vm PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

set(generated_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(game_image "${generated_dir}/game.vm")
set(game_header "${generated_dir}/game_bytecode.h")
add_custom_command(
    OUTPUT "${game_image}" "${game_header}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${generated_dir}"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/asm.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/game/main.vmasm"
            --output "${game_image}" --header "${game_header}"
    DEPENDS tools/asm.py game/main.vmasm src/vm/opcodes.def src/vm/syscalls.def
    VERBATIM
)
add_custom_target(game_bytecode ALL DEPENDS "${game_image}" "${game_header}")

if(CMAKE_SYSTEM_NAME STREQUAL "Emscripten")
    add_executable(retro_snake src/platform/hal_wasm.c)
    set_target_properties(retro_snake PROPERTIES
        OUTPUT_NAME game
        SUFFIX ".js"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/web"
    )
    target_link_options(retro_snake PRIVATE -sENVIRONMENT=web -sFILESYSTEM=0)
    foreach(asset IN ITEMS index.html style.css display.js)
        configure_file("web/${asset}" "web/${asset}" COPYONLY)
    endforeach()
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_executable(retro_snake src/platform/hal_posix.c)
    target_compile_definitions(retro_snake PRIVATE GAME_ENABLE_FILE)
endif()

if(TARGET retro_snake)
    add_dependencies(retro_snake game_bytecode)
    target_sources(retro_snake PRIVATE src/runtime/app.c src/platform/screen.c)
    target_link_libraries(retro_snake PRIVATE retro_vm)
    target_include_directories(retro_snake PRIVATE "${generated_dir}")
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(vm_tests tests/test_vm.c)
    add_executable(snake_tests tests/test_snake.c)
    foreach(target IN ITEMS vm_tests snake_tests)
        add_dependencies(${target} game_bytecode)
        target_link_libraries(${target} PRIVATE retro_vm)
        target_include_directories(${target} PRIVATE "${generated_dir}")
    endforeach()

    set(vm_test_image "${game_image}")
    set(can_run_tests TRUE)
    if(CMAKE_SYSTEM_NAME STREQUAL "Emscripten")
        set(vm_test_image /game.vm)
        target_link_options(vm_tests PRIVATE "SHELL:--embed-file \"${game_image}@/game.vm\"")
        set_property(TARGET vm_tests APPEND PROPERTY LINK_DEPENDS "${game_image}")
        if(NOT CMAKE_CROSSCOMPILING_EMULATOR)
            find_program(NODE_EXECUTABLE NAMES node nodejs)
            if(NOT NODE_EXECUTABLE)
                set(can_run_tests FALSE)
                message(STATUS "Node.js is required to run the WebAssembly VM tests")
            endif()
        endif()
        foreach(target IN ITEMS vm_tests snake_tests)
            set_target_properties(${target} PROPERTIES SUFFIX ".js")
            target_link_options(${target} PRIVATE -sENVIRONMENT=node -sWASM_ASYNC_COMPILATION=0)
            if(NOT CMAKE_CROSSCOMPILING_EMULATOR AND NODE_EXECUTABLE)
                set_property(TARGET ${target} PROPERTY CROSSCOMPILING_EMULATOR "${NODE_EXECUTABLE}")
            endif()
        endforeach()
    endif()
    if(can_run_tests)
        add_test(NAME vm COMMAND vm_tests "${vm_test_image}")
        add_test(NAME snake_rules COMMAND snake_tests rules)
        add_test(NAME snake_fuzz_50000 COMMAND snake_tests fuzz)
    endif()
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT CMAKE_CROSSCOMPILING)
        add_test(NAME posix_terminal COMMAND "${Python3_EXECUTABLE}"
                 "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_posix.py"
                 "$<TARGET_FILE:retro_snake>" "${game_image}")
    endif()
    add_test(NAME assembler COMMAND "${Python3_EXECUTABLE}"
             "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_asm.py")
endif()
