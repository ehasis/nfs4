# The build of the game (spec R08b; the only one since spec R08c; x86-64 only since spec R09c, D42): build/sdl/
# nfs4_sdl.exe + SDL3.dll + linked.map, with Clang x86-64 of llvm-mingw (cmake/llvm-mingw-x86_64.cmake), or with
# GCC x86-64 as the cross-check (cmake/gcc-x86_64.cmake, build/gcc-sdl; spec R09c D43). Run through
# `bash tools/build.sh` (`GCC=1` for GCC, `X87=1 HEADLESS=1` for the x87 build), which first makes the generated
# headers (gen_re.py protos/globals). The i686 build went with spec R09c (the tag i686-final).
#   -DNFS4_HEADLESS=ON: the headless mode (build/headless-sdl, build/gcc-headless-sdl, build/x87-headless-sdl)
#   -DNFS4_X87=ON: the x87 build of verification (spec R09b D18), with -mno-sse everywhere but the SSE shim
#   src/runtime/x87_shim.c
# Flags: D10 (the defaults of Open Watcom's char, enum and overflow), D23 (warnings). Link: D22 (fixed base, no
# relocations, no NX, reproducible).
# Linux x86-64 since spec R10a (D9): cmake/linux-clang.cmake (the product, build/linux-sdl) and cmake/linux-gcc.cmake
# (the cross-check, build/linux-gcc-sdl), with the SDL3 of the system (D3) and an ELF without PIE at a fixed base
# above 4 GB (D18). Linux ARM64 since spec R11a: cmake/linux-arm64-clang.cmake (Clang, cross-compiled in the WSL;
# build/linux-arm64-sdl), run by QEMU. The Windows-only parts (the resources, wsock32, the PE options, SDL3.dll) are under if(WIN32).
cmake_minimum_required(VERSION 3.25)
project(nfs4 C)
if(WIN32)
    enable_language(RC)
endif()

option(NFS4_HEADLESS "the headless mode (src/headless/headless.c)" OFF)
option(NFS4_UNIT_TESTS "the unit tests (tests/unit/unit_tests.cmake) instead of the game (spec R08c T09)" OFF)
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "64 bits only since spec R09c (the i686 build: the tag i686-final)")
endif()
# SDL3 as an interface target, nfs4_sdl3: on Windows the mingw package of ext/ (SDL3.dll beside the exe), on Linux the
# library of the system (spec R10a D3)
add_library(nfs4_sdl3 INTERFACE)
if(WIN32)
    set(NFS4_SDL3 "${CMAKE_SOURCE_DIR}/ext/sdl3-mingw/SDL3-3.4.20/x86_64-w64-mingw32" CACHE PATH
        "SDL3 for mingw (x86-64)")
    target_include_directories(nfs4_sdl3 INTERFACE "${NFS4_SDL3}/include")
    target_link_libraries(nfs4_sdl3 INTERFACE "${NFS4_SDL3}/lib/libSDL3.dll.a")
else()
    find_package(SDL3 REQUIRED CONFIG COMPONENTS SDL3-shared)
    target_link_libraries(nfs4_sdl3 INTERFACE SDL3::SDL3-shared)
endif()

# NFS4_X87 makes the build of verification of D18 of spec R09b: -mno-sse in the game, the runtime, the platform and the
# null driver, whose floats are then x87 as on i686 (spec R09a T02); the calls with a float that leave this code (the
# UCRT, SDL) go through src/runtime/x87_shim.c, compiled with SSE, by the bits of the value in an integer
# (src/include/x87_shim.h). Clang only (spec R09c D43)
option(NFS4_X87 "the x87 build of verification (-mno-sse, D18 of spec R09b)" OFF)
set(NFS4_ARCHFLAGS)
# -fast-isel=false: the FastISel of LLVM (the instruction selector of -O0) fails ("SSE register return with SSE
# disabled") on a call whose float result is thrown away; the SelectionDAG selector takes it (the same IR: every
# variable still stored and reloaded at -O0)
if(NFS4_X87)
    list(APPEND NFS4_ARCHFLAGS -mno-sse "SHELL:-mllvm -fast-isel=false"
        -include "${CMAKE_SOURCE_DIR}/src/include/x87_shim.h")
endif()

# D10; -ffile-prefix-map: no absolute path of the tree in the exe (D12)
set(NFS4_CFLAGS ${NFS4_ARCHFLAGS} -O2 -funsigned-char -fwrapv -fno-strict-aliasing
    -fno-delete-null-pointer-checks -ffp-contract=off "-ffile-prefix-map=${CMAKE_SOURCE_DIR}/=")
# D23: the warnings tied to the ABI are errors; and the conversions between pointer and integer (spec R09a: the code
# is clean for 64 bits; until spec R09c tools/x64_check.sh checked it apart, D42)
set(NFS4_WERR -Werror=implicit-function-declaration -Werror=int-conversion -Werror=incompatible-pointer-types
    -Werror=return-type -Werror=implicit-int -Werror=pointer-to-int-cast -Werror=int-to-pointer-cast)
if(NOT CMAKE_C_COMPILER_ID STREQUAL "GNU")
    list(APPEND NFS4_WERR -Werror=int-to-void-pointer-cast -Werror=void-pointer-to-int-cast)
endif()
# the game: enums of the smallest size (as Open Watcom); its bcopy is its own (seg215), not memmove; the format
# warnings are the original's (bugs kept on purpose). -O0 (D33): every assignment is stored and every read loads
# from memory, as the -op of Open Watcom; at -O1/-O2 LLVM keeps 80-bit x87 values in registers across stores to
# fields, arrays and globals, and the results part from the original's
# NFS4_GAME_OPT (spec R08c T04): the optimization of the game code, -O0 by default; another value only to measure
# (a list: -DNFS4_GAME_OPT="-O2;-fexcess-precision=standard"). Since spec R09c (D41) tools/build.sh gives -O2 to the
# x86-64 builds with SSE: no hidden precision there, and the network is exact against the references of -O0
set(NFS4_GAME_OPT -O0 CACHE STRING "the optimization flags of the game code (D33: -O0)")
set(NFS4_GAMEFLAGS ${NFS4_GAME_OPT} -fshort-enums -fno-builtin-bcopy -Wno-format -Wno-format-security
    -Wno-format-extra-args -Wno-pointer-sign)

# GCC (spec R08c, the cross-check): its object-size analysis sees the game's data as the objects of DATA() in
# nfs4_data.h (a char where the original has a string or a block, src/game/net/seg146_room.c, seg147_npsq.c) and guesses
# ranges it cannot prove in nfs4_libc.c and sdl_ini.c: false positives, off. The call through a function type that
# differs from the definition (the original's convention: a float returned as double, fewer arguments...) has no
# option in GCC; tools/build.sh lets that one message through (the call is made as written, no trap)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    list(APPEND NFS4_CFLAGS -Wno-stringop-overflow -Wno-stringop-overread)
endif()
# Ubuntu's GCC turns on -D_FORTIFY_SOURCE=3 at -O1 and above (Arch's GCC and the Clang of both do not): the libc
# calls would go through the checked variants, and fread warns on an unused result. Off, as in the Clang build (spec
# R10a T09)
if(NOT WIN32 AND CMAKE_C_COMPILER_ID STREQUAL "GNU")
    list(APPEND NFS4_CFLAGS -U_FORTIFY_SOURCE)
endif()

if(NFS4_HEADLESS)
    add_compile_definitions(NFS4_HEADLESS)
endif()
# the headers (spec A12, D11): the common ones of the game, the platform's and the data's (generated or tied to
# the data block: nfs4_data*.h, nfs4_funcs.h, nfs4_globals.h, nfs4_types.h); the #include lines name only the file
include_directories(src/include src/include/platform src/include/data)
add_compile_options(${NFS4_CFLAGS} ${NFS4_WERR})

# D22: a fixed base without relocations (the same addresses every run), no NX (nor in the original), stack and heap
# 1 MB / 64 KB, no gc-sections, no time stamp, no debug information, lld's map in linked.map. The base is above 4 GB
# (D22 of spec R09b), without high-entropy-va: no address of the exe fits in 32 bits, and they repeat from run to run
if(WIN32)
    set(NFS4_IMAGEBASE LINKER:--image-base=0x140000000 LINKER:--disable-high-entropy-va)
else()
    # Linux (spec R10a D18, T03): a PIE, which the kernel loads above 4 GB (0x55..., or 0x7f... with ASLR): no address
    # of the exe fits in 32 bits, as with the base of Windows. A fixed base without PIE cannot be above 4 GB: the
    # start files of the system without PIC (crtbegin.o) have absolute 32-bit relocations. The file is reproducible;
    # its load address changes from run to run, as the heap of Windows
    add_compile_options(-fPIE)
    set(NFS4_IMAGEBASE -pie)
endif()

# the exception guard of the platform (spec R09b T02, D24): a __try/__except in Clang; GCC has none, and its guard is
# the process's top-level filter (spec R09c D44)
if(WIN32 AND NOT CMAKE_C_COMPILER_ID STREQUAL "GNU")
    set_source_files_properties(src/platform/sdl_win32.c PROPERTIES COMPILE_OPTIONS -fms-extensions)
endif()

# the unit tests, with these flags, instead of the game (tools/test_*.sh; spec R08c T09, D48)
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    set(NFS4_CC gcc)
elseif(NFS4_X87)
    set(NFS4_CC x87)
else()
    set(NFS4_CC clang)
endif()
# Linux (spec R10a): linux (Clang), linux-gcc and linux-arm64 (spec R11a), the names of tools/unit_build.sh
if(NOT WIN32)
    if(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
        set(NFS4_CC linux-arm64)
    elseif(NFS4_CC STREQUAL "clang")
        set(NFS4_CC linux)
    else()
        set(NFS4_CC linux-${NFS4_CC})
    endif()
endif()
if(NFS4_UNIT_TESTS)
    include(tests/unit/unit_tests.cmake)
    return()
endif()

# the game: the segment sources (src/game by area, the EA libraries in src/lib; spec A12), the AI driver (spec A02)
# and, headless, the game side of the headless runtime. The list is sorted by file name, not by path: the link order
# stays the one of the segment numbers whatever the folder (A12, D14).
file(GLOB_RECURSE NFS4_GAME_SRC CONFIGURE_DEPENDS src/game/*.c src/lib/*.c)
list(SORT NFS4_GAME_SRC COMPARE FILE_BASENAME)
list(APPEND NFS4_GAME_SRC src/runtime/autodrive.c src/runtime/quickrace.c)
if(NFS4_HEADLESS)
    list(APPEND NFS4_GAME_SRC src/headless/headless_game.c)
endif()
add_library(nfs4_game OBJECT ${NFS4_GAME_SRC})
target_compile_options(nfs4_game PRIVATE ${NFS4_GAMEFLAGS})
target_include_directories(nfs4_game PRIVATE src/headless)     # headless.h

# the runtime and the data (no -fshort-enums)
set(NFS4_CORE_SRC src/runtime/static_main.c src/runtime/nfs4_libc.c src/data/nfs4_data.c)
if(NFS4_HEADLESS)
    list(APPEND NFS4_CORE_SRC src/headless/headless.c src/headless/hl_debug.c)
endif()
# the pointers of the data block (spec R09b D21/D31, tools/data_ptr64.py)
list(APPEND NFS4_CORE_SRC src/data/nfs4_data_ptr.c)
add_library(nfs4_core OBJECT ${NFS4_CORE_SRC})
target_include_directories(nfs4_core PRIVATE src/headless)     # headless.h, for static_main.c
# the SSE shim of the x87 build (D18): the only file with SSE, called by the bits of the floats
if(NFS4_X87)
    add_library(nfs4_x87shim OBJECT src/runtime/x87_shim.c)
    target_compile_options(nfs4_x87shim PRIVATE -msse2)
    target_link_libraries(nfs4_x87shim PRIVATE nfs4_sdl3)
    set(NFS4_SHIM_OBJ $<TARGET_OBJECTS:nfs4_x87shim>)
endif()

# the platform on SDL3 (no -fshort-enums)
add_library(nfs4_plat OBJECT src/platform/sdl_plat.c src/platform/sdl_snd.c src/platform/sdl_thread.c
            src/platform/sdl_file.c src/platform/sdl_sys.c src/platform/sdl_ini.c src/platform/sdl_win32.c
            src/platform/sdl_posix.c src/platform/sdl_net.c src/platform/sdl_video.c
            src/platform/sdl_texpack.c)
target_link_libraries(nfs4_plat PRIVATE nfs4_sdl3)
# the sockets: no tail jump from a wrapper to wsock32, which would put its caller (seg311...) as the caller of the
# import in the import audit (tools/build.sh gives Open Watcom -oc for the same reason)
set_source_files_properties(src/platform/sdl_net.c PROPERTIES COMPILE_OPTIONS -fno-optimize-sibling-calls)
# the null THRASH driver of the headless mode, built into the exe (spec R10a D17; until then drivers/null/nullthra.dll)
if(NFS4_HEADLESS)
    target_sources(nfs4_plat PRIVATE src/headless/nullthrash.c)
endif()

# The name of the executable is not in its content: a rename keeps the SHA-1. Never write the name of the file in the
# source (the fault log is nfs4_fault.log for that reason; nfs4_sdl.log is the name of a log, whatever the exe is called).
if(WIN32)
    # the resources of nfs4.exe (D27); nfs4.rc names nfs4.ico by its own folder
    set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} -I${CMAKE_SOURCE_DIR}/src/res")
    add_executable(nfs4_sdl WIN32
        $<TARGET_OBJECTS:nfs4_core> $<TARGET_OBJECTS:nfs4_plat> $<TARGET_OBJECTS:nfs4_game> ${NFS4_SHIM_OBJ}
        src/res/nfs4.rc)
    # D22 (NFS4_IMAGEBASE and the comment above, at the unit tests)
    target_link_options(nfs4_sdl PRIVATE -s
        ${NFS4_IMAGEBASE} LINKER:--disable-dynamicbase LINKER:--disable-reloc-section
        LINKER:--disable-nxcompat LINKER:--no-insert-timestamp
        "SHELL:-Xlinker --stack -Xlinker 0x100000,0x10000" "SHELL:-Xlinker --heap -Xlinker 0x100000,0x10000"
        "LINKER:-Map=${CMAKE_BINARY_DIR}/linked.map")
    target_link_libraries(nfs4_sdl PRIVATE "${NFS4_SDL3}/lib/libSDL3.dll.a" wsock32)
    add_custom_command(TARGET nfs4_sdl POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${NFS4_SDL3}/bin/SDL3.dll" "${CMAKE_BINARY_DIR}/SDL3.dll")
else()
    # Linux (spec R10a D18): build/linux-sdl/nfs4_sdl (a PIE), stripped, with lld's map in linked.map; the SDL3
    # and the math library of the system
    add_executable(nfs4_sdl
        $<TARGET_OBJECTS:nfs4_core> $<TARGET_OBJECTS:nfs4_plat> $<TARGET_OBJECTS:nfs4_game> ${NFS4_SHIM_OBJ})
    target_link_options(nfs4_sdl PRIVATE -s ${NFS4_IMAGEBASE} "LINKER:-Map=${CMAKE_BINARY_DIR}/linked.map")
    target_link_libraries(nfs4_sdl PRIVATE nfs4_sdl3 m)
endif()
set_target_properties(nfs4_sdl PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
