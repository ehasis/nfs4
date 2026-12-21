# Toolchain of the GCC Linux x86-64 build (spec R10a, D4): the GCC of the system, the cross-check of the Clang build
# on Linux. It links through lld, as the GCC builds of Windows (cmake/gcc-x86_64.cmake). Usage: GCC=1 bash
# tools/build.sh on Linux (build/linux-gcc-sdl, build/linux-gcc-headless-sdl).
set(CMAKE_C_COMPILER gcc)
set(CMAKE_EXE_LINKER_FLAGS_INIT "-fuse-ld=lld")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-fuse-ld=lld")
