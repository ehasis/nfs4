# Builds unit test targets through CMake (spec R08c T09, D48): sourced by tools/test_*.sh. x86-64 only since spec
# R09c (D42; the i686 ones: the tag i686-final).
#   unit_build <clang|gcc|x87> <target>...  -> configures build/unit/cmake-<compiler> (CMakeLists.txt with
#   -DNFS4_UNIT_TESTS=ON: tests/unit/unit_tests.cmake) and builds the targets; each exe goes to build/unit/<test>/.
#   clang and gcc with SSE; x87 is Clang with -DNFS4_X87=ON (the x87 build of verification, spec R09b D18).
#   On Linux (spec R10a) linux (Clang) and linux-gcc, with the toolchain of the system; the exes have no extension
#   ($EXE is .exe on Windows and empty on Linux), and unit_compilers gives the compilers of this system.
#   ARM64=1 (spec R11a T03; in the WSL): the compiler is only linux-arm64 (cmake/linux-arm64-clang.cmake), and $RUN, put
#   before each test exe, is ~/nfs4-arm64/qemu (tools/linux/arm64_env.sh); elsewhere $RUN is empty.
if [ "$(uname -s)" = Linux ]; then EXE=""; else EXE=.exe; fi
RUN=""
if [ -n "$ARM64" ]; then
  if [ "$(uname -s)" != Linux ]; then echo "ARM64=1: run the test in the WSL"; exit 1; fi
  RUN=${NFS4_ARM64:-$HOME/nfs4-arm64}/qemu
fi
unit_compilers() {
  if [ -n "$ARM64" ]; then echo "linux-arm64"; return; fi
  if [ "$(uname -s)" = Linux ]; then echo "linux linux-gcc"; else echo "clang gcc"; fi
}
source tools/toolenv.sh
unit_build() {
  local cc=$1 tc x87=OFF
  shift
  case $cc in
    clang) tc=cmake/llvm-mingw-x86_64.cmake ;;
    gcc)   tc=cmake/gcc-x86_64.cmake ;;
    x87)   tc=cmake/llvm-mingw-x86_64.cmake; x87=ON ;;
    linux) tc=cmake/linux-clang.cmake ;;
    linux-gcc) tc=cmake/linux-gcc.cmake ;;
    linux-arm64) tc=cmake/linux-arm64-clang.cmake ;;
    *)     echo "unit_build: clang, gcc, x87, linux, linux-gcc or linux-arm64"; return 1 ;;
  esac
  # a folder of an i686 configuration (before spec R09c) has another toolchain in its cache
  if [ -f build/unit/cmake-$cc/CMakeCache.txt ] \
     && ! grep -q "^CMAKE_TOOLCHAIN_FILE:.*${tc#cmake/}$" build/unit/cmake-$cc/CMakeCache.txt; then
    rm -rf build/unit/cmake-$cc
  fi
  cmake -S . -B build/unit/cmake-$cc -G Ninja -DCMAKE_TOOLCHAIN_FILE=$tc -DNFS4_UNIT_TESTS=ON -DNFS4_X87=$x87 \
    > /dev/null &&
    cmake --build build/unit/cmake-$cc --target "$@"
}
