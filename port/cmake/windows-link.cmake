# The linker's own script, with the game's memory (src/os.c) as the first section, and game.ld with the underscore that
# C names have in a 32-bit Windows program. Sets LINK.
execute_process(COMMAND ${CMAKE_C_COMPILER} -Wl,--verbose -nostdlib OUTPUT_VARIABLE script ERROR_QUIET)
string(REGEX MATCH "/\\* Default linker script.*" script "${script}")
string(REGEX REPLACE "\n======*.*" "\n" script "${script}")
set(first "  .text  __image_base__ + ( __section_alignment__ < 0x1000 ? . : __section_alignment__ ) :")
string(FIND "${script}" "${first}" found)
if(found EQUAL -1)
    message(FATAL_ERROR "The script of this linker is another one than cmake/windows-link.cmake knows")
endif()
string(REPLACE "${first}" "  .game __image_base__ + __section_alignment__ : { *(.game) }\n  .text BLOCK(__section_alignment__) :"
    script "${script}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/windows.ld "${script}")

file(READ game.ld names)
string(REGEX REPLACE "\n([A-Za-z_])" "\n_\\1" names "${names}")
string(REGEX REPLACE " = ([A-Za-z_])" " = _\\1" names "${names}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/game.ld "${names}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS game.ld)

set(LINK -static -Wl,-T,${CMAKE_CURRENT_BINARY_DIR}/windows.ld ${CMAKE_CURRENT_BINARY_DIR}/game.ld
    -Wl,--image-base,0x50000 -Wl,--disable-dynamicbase -Wl,--disable-reloc-section)
