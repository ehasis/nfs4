# Toolchain of the GCC x86-64 build (spec R09c, D43): GCC x86-64 of WinLibs (16.2.0, posix-seh, UCRT) in
# ext/gcc-x86_64, the cross-check of the Clang x86-64 build, with SSE only (the x87 build is Clang's). As the GCC i686
# of spec R08c, it links through the lld of llvm-mingw (-fuse-ld=lld): the same link options and map format as the
# Clang build (tools/pe_image.py). -static-libgcc: no DLL of GCC in the exe. Usage: GCC=1 bash tools/build.sh
# (build/gcc-sdl, build/gcc-headless-sdl).
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR AMD64)

get_filename_component(NFS4_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(NFS4_GCC_X86_64 "${NFS4_ROOT}/ext/gcc-x86_64" CACHE PATH "GCC x86-64 of WinLibs")
set(NFS4_LLVM_MINGW "${NFS4_ROOT}/ext/llvm-mingw" CACHE PATH "llvm-mingw (lld)")
set(CMAKE_C_COMPILER "${NFS4_GCC_X86_64}/bin/x86_64-w64-mingw32-gcc.exe")
set(CMAKE_RC_COMPILER "${NFS4_GCC_X86_64}/bin/windres.exe")
set(CMAKE_AR "${NFS4_GCC_X86_64}/bin/ar.exe")

# lld from llvm-mingw: -fuse-ld=lld looks for ld.lld in the PATH (tools/toolenv.sh)
set(CMAKE_EXE_LINKER_FLAGS_INIT "-fuse-ld=lld -static-libgcc")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-fuse-ld=lld -static-libgcc")

set(CMAKE_FIND_ROOT_PATH "${NFS4_GCC_X86_64}/x86_64-w64-mingw32")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

# the SDL3 of the x86-64 part of the mingw package
set(NFS4_SDL3 "${NFS4_ROOT}/ext/sdl3-mingw/SDL3-3.4.20/x86_64-w64-mingw32" CACHE PATH "SDL3 for mingw (x86-64)")
