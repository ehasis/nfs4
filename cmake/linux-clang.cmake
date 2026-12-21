# Toolchain of the Linux x86-64 build (spec R10a, D4/D9): the Clang of the system (the apt of the WSL Ubuntu, clang
# and lld), the product on Linux. Usage: bash tools/build.sh on Linux (build/linux-sdl, build/linux-headless-sdl); in
# Git Bash, LINUX=1 bash tools/build.sh runs it in the WSL.
set(CMAKE_C_COMPILER clang)
# lld: the same linker and map format as the Windows builds (tools/static_noasm_check.py)
set(CMAKE_EXE_LINKER_FLAGS_INIT "-fuse-ld=lld")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-fuse-ld=lld")
