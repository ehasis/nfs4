# The portable toolchain in ext/ (spec R08a T01, D7; x86-64 only since spec R09c). Usage: source tools/toolenv.sh
#   ext/llvm-mingw   llvm-mingw 20261202 UCRT (Clang x86-64: x86_64-w64-mingw32-clang; the lld of every build)
#   ext/gcc-x86_64   GCC x86-64 from WinLibs (16.2.0, posix-seh, UCRT; spec R09c): x86_64-w64-mingw32-gcc
#   ext/cmake        CMake 4.5.1
#   ext/ninja        Ninja 1.13.2
#   ext/sdl3-mingw   SDL3-devel-3.4.20-mingw (NFS4_SDL3_MINGW points to its x86-64 part)
# BUILDING.md says where to get each one.
# GCC comes before llvm-mingw in the PATH: llvm-mingw also has an x86_64-w64-mingw32-gcc, which is only an alias of
# Clang. The compilers are also in variables with an absolute path (NFS4_CLANG, NFS4_GCC).
# On Linux (spec R10a, D2/D9) the toolchain is the system's (apt on Ubuntu or the WSL: clang, lld, gcc, cmake, ninja,
# libsdl3-dev), and Python is python3.
if [ "$(uname -s)" = Linux ]; then
  export NFS4_CLANG=clang NFS4_GCC=gcc NFS4_PY=python3
  return 0 2>/dev/null || exit 0
fi
export NFS4_PY=python
_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
# chamado de um programa Windows (python), o pwd pode dizer D:/...: os dois-pontos partiriam o PATH
_root="$(cygpath -u "$_root" 2>/dev/null || echo "$_root")"
export NFS4_LLVM_MINGW="$_root/ext/llvm-mingw"
export NFS4_GCC_X86_64="$_root/ext/gcc-x86_64"
export NFS4_SDL3_MINGW="$_root/ext/sdl3-mingw/SDL3-3.4.20/x86_64-w64-mingw32"
export NFS4_CLANG="$NFS4_LLVM_MINGW/bin/x86_64-w64-mingw32-clang"
export NFS4_GCC="$NFS4_GCC_X86_64/bin/x86_64-w64-mingw32-gcc"
export PATH="$_root/ext/cmake/bin:$_root/ext/ninja:$NFS4_GCC_X86_64/bin:$NFS4_LLVM_MINGW/bin:$PATH"
unset _root
