set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR s390x)
if(NOT DEFINED CMAKE_C_COMPILER)
    set(CMAKE_C_COMPILER s390x-linux-gnu-gcc)
endif()
# We use static glibc and no atomics. Fedora's cross GCC may add a
# target libatomic that the glibc sysroot package does not provide.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static -specs=\"${CMAKE_CURRENT_LIST_DIR}/s390x.specs\"")

find_program(QEMU_S390X NAMES qemu-s390x qemu-s390x-static REQUIRED)
set(CMAKE_CROSSCOMPILING_EMULATOR "${QEMU_S390X}")
