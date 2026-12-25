# The unit tests (spec R08c T09, D48), with the flags of the game and of the platform from CMakeLists.txt, which
# include()s this file with -DNFS4_UNIT_TESTS=ON instead of the game (the source paths are those of the top folder):
# the tools/test_*.sh scripts configure build/unit/cmake-clang (or build/unit/cmake-gcc with cmake/gcc-x86_64.cmake),
# build their target and run it. Each test exe goes to build/unit/<test>/. Until spec R08c these were built by Open
# Watcom in the scripts (the tag ow-final).
set(NFS4_UNIT "${CMAKE_SOURCE_DIR}/build/unit")
set(NFS4_TESTW -Wall -Werror)
# the link options of the game (D22 of spec R08b), for the tests of what depends on them (the exception guard)
if(WIN32)
    set(NFS4_GAMELINK -s ${NFS4_IMAGEBASE} LINKER:--disable-dynamicbase LINKER:--disable-reloc-section
        LINKER:--disable-nxcompat LINKER:--no-insert-timestamp)
else()
    set(NFS4_GAMELINK -s ${NFS4_IMAGEBASE})       # Linux (spec R10a D18)
    link_libraries(m)                             # the math library of the system (floor, ceil...)
endif()

function(nfs4_test name dir)
    add_executable(${name} ${ARGN})
    set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${NFS4_UNIT}/${dir}")
    target_compile_options(${name} PRIVATE ${NFS4_TESTW})
endfunction()

# the compiler layer (spec R08a T02): src/include/cc.h with the flags of the game (-O0) and of the platform (-O2)
nfs4_test(cc_game cc tests/unit/src/cc.c)
target_compile_options(cc_game PRIVATE ${NFS4_GAMEFLAGS})
nfs4_test(cc_plat cc tests/unit/src/cc.c)
set_target_properties(cc_game PROPERTIES OUTPUT_NAME cc_${NFS4_CC}_game)
set_target_properties(cc_plat PROPERTIES OUTPUT_NAME cc_${NFS4_CC}_plat)

# the game's C library (spec R08a T03), with nfs4_libc.c as in the game (no -fshort-enums), and the probe of the
# system's and of the math of cc.h (spec R08b T01, A06 D9)
nfs4_test(test_libc libc tests/unit/src/nfs4_libc.c src/runtime/nfs4_libc.c)
nfs4_test(libc_cmp libc_cmp tests/unit/src/libc_cmp.c)
set_target_properties(libc_cmp PROPERTIES OUTPUT_NAME libc_cmp_${NFS4_CC})
# the x87 build (spec A07 T02): floor, ceil and strtod through the SSE shim, as in the game
if(NFS4_X87)
    add_library(libc_cmp_shim OBJECT src/runtime/x87_shim.c)
    target_compile_options(libc_cmp_shim PRIVATE -msse2)
    target_link_libraries(libc_cmp_shim PRIVATE nfs4_sdl3)
    target_link_libraries(libc_cmp PRIVATE libc_cmp_shim nfs4_sdl3)
    add_custom_command(TARGET libc_cmp POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${NFS4_SDL3}/bin/SDL3.dll" "${NFS4_UNIT}/libc_cmp/SDL3.dll")
endif()

# the platform's exception guard (spec R08a T06), with the link options of the game
nfs4_test(sdl_exc sdl_exc tests/unit/src/sdl_exc.c src/platform/sdl_win32.c src/platform/sdl_posix.c)
set_target_properties(sdl_exc PROPERTIES OUTPUT_NAME sdl_exc_${NFS4_CC})
target_link_options(sdl_exc PRIVATE ${NFS4_GAMELINK})
# GCC (spec R09c T02): the deliberate faults (a write to 0x10, a read of 0x190) are out of bounds of an object at
# address zero, and the read is set but not used, for its warnings
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(sdl_exc PRIVATE -Wno-array-bounds -Wno-unused-but-set-variable)
endif()

# the differential tests of the platform against Win32 (spec R03 T06-T08, R03b T02)
nfs4_test(sdl_file sdl_file tests/unit/src/sdl_file.c src/platform/sdl_file.c)
set_target_properties(sdl_file PROPERTIES OUTPUT_NAME sdl_file_test)
target_link_libraries(sdl_file PRIVATE nfs4_sdl3)
if(WIN32)
    add_custom_command(TARGET sdl_file POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${NFS4_SDL3}/bin/SDL3.dll" "${NFS4_UNIT}/sdl_file/SDL3.dll")
endif()
# the paths outside Windows (spec R10a T05): the platform's files, the ini files and the game's C library on the
# translation of the paths (sdlf_path), and the text mode of nfs4_fopen
nfs4_test(sdl_path sdl_path tests/unit/src/sdl_path.c src/platform/sdl_file.c src/platform/sdl_ini.c
          src/runtime/nfs4_libc.c src/platform/sdl_posix.c)
set_target_properties(sdl_path PROPERTIES OUTPUT_NAME sdl_path_${NFS4_CC})
target_link_libraries(sdl_path PRIVATE nfs4_sdl3)

nfs4_test(sdl_ini sdl_ini tests/unit/src/sdl_ini.c src/platform/sdl_ini.c)
set_target_properties(sdl_ini PROPERTIES OUTPUT_NAME sdl_ini_test)
# GCC (spec R10a T09, T10; its Windows build has no _FORTIFY_SOURCE either): put() of sdl_ini.c seen with an ini file
# of SIZE_MAX bytes, where the size check would wrap (-Warray-bounds, -Wrestrict; the -Wall of the tests makes them
# errors). No file has that size
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    target_compile_options(sdl_path PRIVATE -Wno-array-bounds -Wno-restrict)
    target_compile_options(sdl_ini PRIVATE -Wno-array-bounds -Wno-restrict)
endif()
nfs4_test(sdl_net sdl_net tests/unit/src/sdl_net.c src/platform/sdl_net.c)
set_target_properties(sdl_net PROPERTIES OUTPUT_NAME sdl_net_test)
if(WIN32)
    target_link_libraries(sdl_net PRIVATE wsock32)
endif()

# the texture packs of the video driver (spec A15), without OpenGL
nfs4_test(sdl_texpack sdl_texpack tests/unit/src/sdl_texpack.c src/platform/sdl_texpack.c)
set_target_properties(sdl_texpack PROPERTIES OUTPUT_NAME sdl_texpack_${NFS4_CC})
target_link_libraries(sdl_texpack PRIVATE nfs4_sdl3)
if(WIN32)
    add_custom_command(TARGET sdl_texpack POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${NFS4_SDL3}/bin/SDL3.dll" "${NFS4_UNIT}/sdl_texpack/SDL3.dll")
endif()

# the layouts of nfs4_types.h (symbols/types, tools/merge_types.py): compiled only, the asserts are static
file(WRITE "${CMAKE_BINARY_DIR}/t_types.c"
    "/* smoke test: nfs4_types.h compiles on its own */\n#include \"nfs4_types.h\"\nint main(void) { return 0; }\n")
add_library(types OBJECT symbols/types/nfs4_types_check.c "${CMAKE_BINARY_DIR}/t_types.c")
target_compile_options(types PRIVATE ${NFS4_GAMEFLAGS} ${NFS4_TESTW})


# the macros of the places with a pointer (spec R09b T03, src/include/ptr64.h), with the layout of D28
nfs4_test(ptr64 ptr64 tests/unit/src/ptr64.c)
target_compile_options(ptr64 PRIVATE ${NFS4_GAMEFLAGS})
set_target_properties(ptr64 PROPERTIES OUTPUT_NAME ptr64_${NFS4_CC})
