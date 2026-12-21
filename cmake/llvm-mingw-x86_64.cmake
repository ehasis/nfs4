# Toolchain of the x86-64 build (spec R09b T01, D22; the only Clang one since spec R09c): llvm-mingw (Clang x86-64, the
# UCRT, lld) in ext/llvm-mingw, as set up by tools/toolenv.sh. Usage: cmake -DCMAKE_TOOLCHAIN_FILE=
# cmake/llvm-mingw-x86_64.cmake ... (tools/build.sh)
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR AMD64)

get_filename_component(NFS4_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(NFS4_LLVM_MINGW "${NFS4_ROOT}/ext/llvm-mingw" CACHE PATH "llvm-mingw")
set(CMAKE_C_COMPILER "${NFS4_LLVM_MINGW}/bin/x86_64-w64-mingw32-clang.exe")
set(CMAKE_RC_COMPILER "${NFS4_LLVM_MINGW}/bin/x86_64-w64-mingw32-windres.exe")
set(CMAKE_AR "${NFS4_LLVM_MINGW}/bin/x86_64-w64-mingw32-llvm-ar.exe")

set(CMAKE_FIND_ROOT_PATH "${NFS4_LLVM_MINGW}/x86_64-w64-mingw32")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

# the SDL3 of the x86-64 part of the mingw package
set(NFS4_SDL3 "${NFS4_ROOT}/ext/sdl3-mingw/SDL3-3.4.20/x86_64-w64-mingw32" CACHE PATH "SDL3 for mingw (x86-64)")
