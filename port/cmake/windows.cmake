# Windows, 32-bit, with GCC (MinGW-w64): on Linux from the package g++-mingw-w64-i686. Not Visual Studio: port/game.ld,
# which gives the game's variables their addresses, is for the GNU linker.
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86)
find_program(MINGW_GCC NAMES i686-w64-mingw32-gcc-posix i686-w64-mingw32-gcc REQUIRED)
find_program(MINGW_GXX NAMES i686-w64-mingw32-g++-posix i686-w64-mingw32-g++ REQUIRED)     # a few files of SDL
find_program(MINGW_RC NAMES i686-w64-mingw32-windres REQUIRED)
set(CMAKE_C_COMPILER ${MINGW_GCC})
set(CMAKE_CXX_COMPILER ${MINGW_GXX})
set(CMAKE_RC_COMPILER ${MINGW_RC})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)
