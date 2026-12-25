# Wacky Wheels for Linux and Windows

The decompiled game (`src/game`) and its sound library (`src/ass`), compiled for Linux and Windows, with SDL3 for the window,
keyboard and sound and SDL_GPU (Vulkan) for the picture. You need your own copy of the registered game, version 1.1.

## Build for Linux

On Ubuntu, Debian, Pop!_OS or Mint:

```sh
sudo dpkg --add-architecture i386 && sudo apt update
sudo apt install cmake pkg-config gcc-multilib \
    libx11-dev libxext-dev libxcursor-dev libxi-dev libxfixes-dev libxrandr-dev libxss-dev \
    libwayland-dev libxkbcommon-dev libegl-dev libpulse-dev libasound2-dev \
    libx11-6:i386 libxext6:i386 libxcursor1:i386 libxi6:i386 libxfixes3:i386 libxrandr2:i386 libxss1:i386 \
    libwayland-client0:i386 libxkbcommon0:i386 libpulse0:i386 libvulkan1:i386 mesa-vulkan-drivers:i386

cd port
cmake --preset linux
cmake --build --preset linux -j 8
```

The first configure downloads SDL 3.4.22 and checks its SHA-256. The game is a 32-bit program (its structures hold
4-byte pointers), so it needs 32-bit libraries and a 32-bit Vulkan driver. For NVIDIA's own driver that is
`libnvidia-gl-NNN:i386`, with the number of the installed driver.

## Build for Windows

On Linux as well, with MinGW; the result is one file, `build/windows/wackywheels.exe`:

```sh
sudo apt install cmake g++-mingw-w64-i686

cd port
cmake --preset windows
cmake --build --preset windows -j 8
```

GitHub builds it too: Actions, Port, the latest run, `wackywheels-windows` (you have to be signed in). Visual Studio
can't build it, as the addresses of the game's variables are given to the GNU linker.

It needs Windows 10 or later and a graphics driver with Vulkan, which those of NVIDIA, AMD and Intel have.

## Play

On Linux, from the top of the repository:

```sh
build/port/wackywheels --game /path/to/WACKY
```

On Windows, put `wackywheels.exe` in the folder of the game, next to `WW.EXE`, and start it. Windows may warn that it
doesn't know the program, as it is not signed: More info, Run anyway.

| Option | |
|---|---|
| `--game FOLDER` | the folder with `WW.EXE`; without it the current one, or else the program's own. It is only read |
| `--save FOLDER` | where settings, saved games and records go; without it `~/.local/share/wackywheels`, or `%APPDATA%\wackywheels` |
| `--fullscreen` | start on the whole screen; Alt+Enter switches |
| `--no-sound` | no music or effects |
| `--name NAME` | your name on the network; the computer's name without it |
| `--join ADDRESS` | a host for JOIN GAME to list, on a network where the search doesn't find it |

Anything else goes to the game as its own command line. Player one's keys, unless changed in the game: left and right
arrow to steer, Alt to accelerate, Ctrl to fire, down arrow to brake, Space to hop.

Not there: joysticks and gamepads, and sound cards other than the Sound Blaster with its OPL2.

### On the network

COMM-BAT PLAY in the menu is for the local network now, no longer for a modem or a cable. One player chooses HOST GAME,
the others JOIN GAME and then the host's name. All need the port; Linux and Windows can play together.

**COMM-BAT FOR TWO** is the game's own link. The host is player one, and controls the menus: head to head, all cars or
shoot-out, on a split screen or a whole one each.

**RACE FOR 2 TO 8** is new. Everybody picks an animal in the lobby with the left and right arrow keys; the host also picks
one of the 15 tracks, the laps, the engines and who fills the empty places: nobody, or the computer's amateur, pro or
champion drivers. The race ends 30 seconds after the first is over the line, or soon after the last player. Esc opens a
menu while the race goes on: there a player can leave, and the host can end the race. After the results all are in the
lobby again. There are no crashes that end your race, no lives and no music during it.

It uses port 19940, TCP and UDP. A firewall on the host has to let that in (`sudo ufw allow 19940`; Windows asks the first time: allow
private networks). One on the other
computer may stop the answers to the search: `--join` with the address on the host's screen does without it. Only
addresses of the local network are accepted. The host's name is visible to everyone there while it waits.

## How it works

| File | What it does |
|---|---|
| `CMakeLists.txt`, `cmake/original.cmake` | compiles copies of `src/game` and `src/ass`. A few lines that gcc refuses, or that read through NULL, are replaced in the copy; the build stops if one of them is no longer in the source |
| `compat/` | Watcom's headers and keywords |
| `game.ld` | the address of each global variable of the game |
| `cmake/windows*.cmake` | the compiler for Windows, and the memory map of the program there |
| `src/os.c` | what Linux and Windows do differently |
| `src/data.c` | puts the data of the player's `WW.EXE` at 0x60000, where the game had it, with its pointers corrected |
| `src/video.c`, `src/input.c` | the 40 KB of assembler (`src/wwasm.asm`) as C: drawing, palette, keyboard |
| `src/gpu.c`, `src/shaders/` | the picture as a texture of palette indices and one of colours, in 4:3 |
| `src/timer.c` | the library's task manager, on a thread |
| `src/audio.c`, `src/cards.c` | the Sound Blaster: digital sound, and the OPL2 by Nuked OPL3 (`third_party/`, LGPL) |
| `src/lan.c` | the connections, and the search for a host |
| `src/lan_race.c` | the race for 2 to 8: lobby, positions, shots, places, results |
| `src/files.c`, `src/dos.c` | files in the two folders, and what the game calls of DOS and Watcom's library |

**Interrupts.** The game runs on its own thread. The timer and the sound call into it from theirs, as interrupts did,
and one lock stands for `cli` and `sti`.

**Timing.** The menus don't wait for a key to be released, and the fades wait for the monitor at each colour. On a fast
computer one press of Enter would go through several menus. So `video.c` takes the time the original's port accesses
took: 1020 ns for a read, 765 for a write, and a line of the monitor every 31.8 us.

**The link.** In a link game both computers run the whole race and only send each other the keys, once a frame, with a
checksum and a number (`net_key` in `src/game`). That is unchanged; `CMakeLists.txt` replaces the bodies of the
functions that read and write a byte. So the race waits for the slower side, and is the same on both.

**The game's memory on Windows.** The data has to lie at 0x60000, and by the time a Windows program runs, the system has
put things of its own there. So the program itself is loaded at 0x50000, below everything else, and its first section
is empty space that covers the game's data.

**Shaders** are in the source as SPIR-V. After a change: `port/src/shaders/compile.sh` (needs `glslangValidator`).

## Tests

`ctest --preset linux` needs nothing of the game. `port/tests/check.sh` compares the port with the original; it needs
the game in `original/`, the captures of `captures/MANIFEST.md` and `.work/venv` (`setup.sh`).

| Part | What must be equal |
|---|---|
| `asm` | 33 assembler routines and `rand`: the bytes of `WW.EXE` in an emulated CPU and the C, on the same random memory |
| `title` | every pixel of the title screen |
| `menus` | the ENGINES menu and the track's overview after eleven presses of Enter, but for moving parts |
| `music` | the notes of the Apogee song and their time |
| `race` | 600 frames of a race: the records of all eight players, byte for byte |
| `drive` | 800 frames with the player driving, and the records of the karts |

`port/tests/lan.py` plays the link game with two copies on this computer, which must have the same race in every frame:
each mode, a slow line, the next race, a player who disappears. It also plays the race for 2 to 8 with two, three or four
copies: all must agree on the hits, the places and the times. It takes about eight minutes; `race8` runs only when you name it.

`WINDOWS=1 port/tests/check.sh` and `WINDOWS=join port/tests/lan.py` (or `host`, `both`) do the same with the Windows
program, under Wine.

For tests the game listens to these variables: `PORT_HEADLESS=1` (no window, no sound), `PORT_KEYS=ms:scancode,...`,
`PORT_SHOTS=ms:file.png,...`, `PORT_WAV=file`, `PORT_EXIT=ms`, `PORT_LAN=port`,
`PORT_LAN_PILOT=1` (the race for 2 to 8 drives itself), `PORT_LAN_TRACE=file` (what happens in it),
`PORT_GPU_DEBUG=1`.
