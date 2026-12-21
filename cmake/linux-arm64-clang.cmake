# Toolchain of the Linux ARM64 build (spec R11a D1): the Clang of the WSL Ubuntu (x86-64), cross-compiling with the
# ARM64 libraries of ~/nfs4-arm64/sysroot (tools/linux/arm64_env.sh makes it; NFS4_ARM64 changes the folder). Usage:
# ARM64=1 LINUX=1 bash tools/build.sh in Git Bash (build/linux-arm64-sdl, build/linux-arm64-headless-sdl).
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
if(DEFINED ENV{NFS4_ARM64})
    set(NFS4_ARM64_TOP "$ENV{NFS4_ARM64}")
else()
    set(NFS4_ARM64_TOP "$ENV{HOME}/nfs4-arm64")
endif()
if(NOT EXISTS "${NFS4_ARM64_TOP}/ok")
    message(FATAL_ERROR "no ARM64 libraries in ${NFS4_ARM64_TOP}: bash tools/linux/arm64_env.sh in the WSL")
endif()
set(CMAKE_SYSROOT "${NFS4_ARM64_TOP}/sysroot")
set(CMAKE_C_COMPILER clang)
set(CMAKE_C_COMPILER_TARGET aarch64-linux-gnu)
set(CMAKE_LIBRARY_ARCHITECTURE aarch64-linux-gnu)
# lld: the same linker and map format as the other builds (tools/static_noasm_check.py); the libraries that SDL3 needs
# are found in the sysroot
set(CMAKE_EXE_LINKER_FLAGS_INIT
    "-fuse-ld=lld -Wl,-rpath-link,${NFS4_ARM64_TOP}/sysroot/usr/lib/aarch64-linux-gnu")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-fuse-ld=lld")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
