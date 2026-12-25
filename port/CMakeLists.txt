# Wacky Wheels for Linux and Windows: the matching source (src/ww.c, src/ass) on SDL3, drawn with SDL_GPU.
#
#   cmake --preset linux && cmake --build --preset linux -j 8        (or windows; in this folder; port/README.md)
cmake_minimum_required(VERSION 3.24)
project(wackywheels C)

# The game's structures hold pointers of four bytes, and its data sits at fixed addresses.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "The game is a 32-bit program. In the port folder: cmake --preset linux, or windows")
endif()
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
set(ORIGINAL ${CMAKE_CURRENT_SOURCE_DIR}/../src)
include(cmake/original.cmake)
include(CheckCCompilerFlag)

# ---- the original source

# The assignments to a cast, and the double declarations, are Watcom's C and not gcc's. OR_NULL_PAGE: in time
# trial the first frame is drawn before the kart has its ground, and the game reads through NULL (compat/watcom.h).
game_source(${ORIGINAL}/game GAME_TEXT)
original_source(GAME ww.c
    "fade_in((unsigned char *)fade_pal = main_pal);" "fade_in((unsigned char *)(fade_pal = main_pal));" 3
    "void FX_StopSound(int handle);\n" "int FX_StopSound(int handle);\n" 1
    "void scores_show();" "void scores_show(short, int);" 1
    "cursurf = curkart->ground;" "cursurf = OR_NULL_PAGE(curkart->ground);" 1
    "cursurf = curkart->dust;" "cursurf = OR_NULL_PAGE(curkart->dust);" 2
    # The link game over the network (src/lan.c): the bytes, the end of a connection, and the menus.
    "short com_getc(void)\n{\n    short c;\n\n" "short com_getc(void)\n{\n    short c;\n\n    return lan_getc();\n" 1
    "void com_putc(char c)\n{\n    short out;\n\n" "void com_putc(char c)\n{\n    short out;\n\n    lan_putc(c); return;\n" 1
    "void com_close(void)\n{\n" "void com_close(void)\n{\n    lan_close(); return;\n" 1
    "while (ticks - t0 < timeout);" "while (ticks - t0 < timeout && !lan_lost());" 1
    "        c = com_getc();\n        if (last_scan == KEY_ESC) {" "        c = com_getc();\n        if (last_scan == KEY_ESC || lan_lost()) {" 1
    " MODEM           " " HOST GAME       " 1
    " SERIAL CABLE    " " JOIN GAME       " 1
    "linktype = menu_choice;\n                menu_choice = 1;" "linktype = 2;" 1
    "menu_kind = MENU_PLAYER;\n                menu_choice = menu(2, menu_fade, 0, 0);" "" 1
    "sendfail = baud_menu()" "sendfail = lan_connect(netgame == 1)" 1
    "sendfail = 0;\n                link_open();" "comopen = 1;" 1
    "if (musicon && !musicpaused) {" "if (0) {" 1                 # the music plays on
    # Linked, both computers must do the same with the same keys. The game's menus also looked at the computer's own
    # arrow keys: the pointers moved apart, and one side missed the other's Enter and stayed a screen behind.
    "if (ctl_down || key_down) {" "if (ctl_down || key_down && !linked) {" 2
    "if (ctl_up || key_up) {" "if (ctl_up || key_up && !linked) {" 2
    # (Keep the number of lines: the tests set breakpoints by src/ww.c.) And the engines menu starts at the computer's own last choice: player two takes player one's.
    "net_error = net_key(edition, 0, 0);"
    "net_error = net_key(edition, engine, 0); if (netgame == 2 && !net_error && *(char *)&chat_in) engine = *(char *)&chat_in;" 1
    # The race for 2 to 8 (src/lan_race.c): it runs in the race for one player. Each change does nothing without lan_racing.
    "    if (duck_shoot)\n        nplayers = 7;\n    if (shoot_out || duck_shoot)"
    "    if (duck_shoot)\n        nplayers = 7;\n    if (lan_racing) nplayers = lan_drivers - 1; if (shoot_out || duck_shoot)" 1
    "if (!shoot_out && !duck_shoot && !netgame && race_class != TIME_TRIAL) {"
    "if (!shoot_out && !duck_shoot && !netgame && !lan_racing && race_class != TIME_TRIAL) {" 1
    "    class_set();\n    drivers_reset();"
    "    class_set();\n    drivers_reset(); lan_grid();" 1
    "lights_x = view_x + 40;"
    "lights_x = (lan_racing ? order_a[0] : view_x) + 40;" 1
    "    ticks = 0;\n    ticks2 = 0;\n    if (lights_shown) {"
    "    lan_begin(); ticks = 0;\n    ticks2 = 0;\n    if (lights_shown) {" 1
    "    if (netgame)\n        frame_ticks = 12;"
    "    if (netgame || lan_racing)\n        frame_ticks = 12;" 1
    "    frame_began = ticks;\n    if (netgame) {"
    "    frame_began = ticks; if (lan_frame()) goto out;\n    if (netgame) {" 1
    "    if (!rest_done)\n        race_frame2();"
    "    if (!rest_done)\n        race_frame2(); lan_overlay();" 1
    "nlaps + 1 && !race_over && !fall_state && !two_race) {"
    "nlaps + 1 && !race_over && !fall_state && !two_race && lan_placed()) {" 1
    "    if (race_over) {\n        switch"
    "    if (race_over && !lan_racing) {\n        switch" 1
    "if (esc_now && !race_over &&"
    "if (esc_now && !lan_racing && !race_over &&" 1
    "    kart_buttons();\n    kart_frame();\n    players[0].x"
    "    lan_keys(); kart_buttons();\n    kart_frame();\n    players[0].x" 1
    "if (!netgame && !demo_state && last_scan == 0xc5)"
    "if (!netgame && !lan_racing && !demo_state && last_scan == 0xc5)" 1
    "r = wait_input(1);\n        escaped = r;\n        if (r)\n            return;"
    "r = lan_racing ? 0 : wait_input(1);\n        escaped = r;\n        if (r)\n            return;" 1
    "drv != 1) && drv != 0)"
    "drv != 1) && drv != 0 && !lan_remote(drv))" 1
    "(two_race && drv < 2))\n            kart_dirframe();"
    "(two_race && drv < 2) || lan_human(drv))\n            kart_dirframe();" 1
    "if (karts[i].lap == nlaps + 1 && players[i].place == 0) {"
    "if (karts[i].lap == nlaps + 1 && players[i].place == 0 && !lan_finish(i)) {" 1
    "if (players[i].lap == nlaps + 1 && players[i].place == 0) {"
    "if (players[i].lap == nlaps + 1 && players[i].place == 0 && !lan_finish(i)) {" 1
    "        if (two_race && i == 1)\n            continue;"
    "        if (two_race && i == 1 || lan_remote(i))\n            continue;" 1
    "if (curdriver->touched == 2 || karts[i].jump != 0) {"
    "if (curdriver->touched == 2 || karts[i].jump != 0 || lan_not_ours(i)) {" 1
    "            hit_what = HIT_DRIVER;\n            return;\n        }\n        curdriver++;\n    }\n}\n\n/* 0x21de0"
    "            hit_what = HIT_DRIVER; lan_hit(i);\n            return;\n        }\n        curdriver++;\n    }\n}\n\n/* 0x21de0" 1
    "curshot->nframes = shot_frames;"
    "curshot->nframes = shot_frames; lan_shot();" 1
    "if (duck_shoot || kid_mode)"
    "if (duck_shoot || kid_mode || lan_racing)" 1
    "two_race == 0 && duck_shoot == 0 && kid_mode == 0"
    "two_race == 0 && duck_shoot == 0 && kid_mode == 0 && !lan_racing" 1)
set(EXTRA ${CMAKE_CURRENT_SOURCE_DIR}/../tools/link/extra.c)    # two functions that ww.c leaves out

# The sound library, down to its card drivers. The music volume is set before there is a song: NULL again.
original_source(SOUND ass/FMCHIP.C
    "if ( ( ( FEEDBACK * )&FM_ChannelTimbre[ channel ][ 10 ] )->Connection )"
    "if ( FM_ChannelTimbre[ channel ] && ( ( FEEDBACK * )&FM_ChannelTimbre[ channel ][ 10 ] )->Connection )" 1)
foreach(module FMSONG FX_MAN LL_MAN MULTIVOC MUSIC PITCH USRHOOKS)
    original_source(SOUND ass/${module}.C)
endforeach()
# DOS doesn't care how a header's name is written: the source has it in lower case, the files in upper case.
set(HEADERS ${CMAKE_CURRENT_BINARY_DIR}/original/include)
file(GLOB headers RELATIVE ${ORIGINAL}/ass ${ORIGINAL}/ass/*.H)
list(REMOVE_ITEM headers INTERRUP.H)                            # compat/interrupt.h
foreach(header ${headers})
    string(TOLOWER ${header} lower)
    configure_file(${ORIGINAL}/ass/${header} ${HEADERS}/${lower} COPYONLY)
endforeach()

# Watcom's rules: char is unsigned, structures are packed (the game's), integers wrap. -O0 for the game: it
# waits in empty loops for counters that the timer changes, and does not call them volatile.
set(WATCOM -std=gnu89 -w -fno-builtin -funsigned-char -fwrapv -fno-strict-aliasing -fno-stack-protector
    -include ${CMAKE_CURRENT_SOURCE_DIR}/compat/watcom.h)
check_c_compiler_flag("-Werror -fpermissive" HAVE_FPERMISSIVE)   # gcc 14 and later: the old C is an error without
if(HAVE_FPERMISSIVE)
    list(APPEND WATCOM -fpermissive)
endif()

add_library(original OBJECT ${GAME} ${EXTRA})
target_compile_options(original PRIVATE ${WATCOM} -O0 -fpack-struct=1)
target_compile_definitions(original PRIVATE main=game_main)
target_include_directories(original PRIVATE compat)

add_library(sound OBJECT ${SOUND})
target_compile_options(sound PRIVATE ${WATCOM} -O1)
target_compile_definitions(sound PRIVATE LIBVER_ASSREV=19941101L)   # the revision in Wacky Wheels
target_include_directories(sound PRIVATE compat ${HEADERS})

# ---- SDL3

option(PORT_SYSTEM_SDL "Use the SDL3 of the system (a 32-bit one)" OFF)
if(PORT_SYSTEM_SDL)
    find_package(SDL3 REQUIRED CONFIG)
else()
    if(NOT WIN32)
        include(cmake/lib32.cmake)
    endif()
    include(FetchContent)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    set(SDL_X11_XTEST OFF CACHE BOOL "" FORCE)
    set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL3
        URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz
        URL_HASH SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
        SYSTEM
    )
    FetchContent_MakeAvailable(SDL3)
endif()

# ---- the port

add_library(opl3 OBJECT third_party/nukedopl/opl3.c)
target_compile_options(opl3 PRIVATE -O2 -w)

add_library(pc OBJECT src/audio.c src/cards.c src/data.c src/dos.c src/files.c src/input.c src/lan.c src/lan_race.c src/os.c src/timer.c src/video.c)
target_compile_options(pc PRIVATE -std=gnu11 -Wall -Wextra -fno-strict-aliasing)
target_include_directories(pc PRIVATE compat src third_party/nukedopl ${HEADERS})
target_compile_definitions(pc PRIVATE LIBVER_ASSREV=19941101L)
target_link_libraries(pc PUBLIC SDL3::SDL3)

# game.ld gives the game's variables their addresses. They are low, so the program can't be moved (-no-pie).
# Its own names stay inside: a driver's library has functions called `map` and `sound` too.
set_target_properties(original sound opl3 pc PROPERTIES C_VISIBILITY_PRESET hidden)
if(WIN32)
    include(cmake/windows-link.cmake)
    target_link_libraries(pc PUBLIC ws2_32)
else()
    set(LINK -no-pie ${CMAKE_CURRENT_SOURCE_DIR}/game.ld)
endif()

add_executable(wackywheels WIN32 src/main.c src/gpu.c)
target_compile_options(wackywheels PRIVATE -std=gnu11 -Wall -Wextra)
set_target_properties(wackywheels PROPERTIES C_VISIBILITY_PRESET hidden LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/game.ld)
target_link_libraries(wackywheels PRIVATE original sound opl3 pc SDL3::SDL3 m)
target_link_options(wackywheels PRIVATE ${LINK})

# ---- tests. These need nothing of the game; port/tests/check.sh has the ones that do.

enable_testing()
add_test(NAME help COMMAND wackywheels --help)
add_test(NAME no_game COMMAND wackywheels --game ${CMAKE_CURRENT_SOURCE_DIR})
set_tests_properties(no_game PROPERTIES WILL_FAIL ON ENVIRONMENT PORT_HEADLESS=1)

# for port/tests/asmtest.py, which compares the C of the assembler routines with the game's bytes
add_executable(asmdriver tests/asmdriver.c)
target_compile_options(asmdriver PRIVATE -std=gnu11 -Wall -Wextra)
target_include_directories(asmdriver PRIVATE compat src)
set_target_properties(asmdriver PROPERTIES C_VISIBILITY_PRESET hidden)
target_link_libraries(asmdriver PRIVATE original sound opl3 pc SDL3::SDL3 m)
target_link_options(asmdriver PRIVATE ${LINK})
