/* os.c: what Linux and Windows do differently, but for the sockets (lan.c). */
#include <stdio.h>
#include <string.h>

#include "port.h"

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>

/* Windows has put things of its own below 1 MB by the time a program starts. So the program itself lies there: it is
 * loaded at 0x50000, and this empty section of it, its first, covers the game's data (cmake/windows.cmake). */
__asm__(".section .game, \"bw\"\n"
        ".globl _game_memory\n"
        "_game_memory: .space 0x43000\n"
        ".text\n");
extern uint8_t game_memory[];

uint8_t *os_memory(uint32_t at, uint32_t size)
{
    uint32_t start = (uint32_t)(uintptr_t)game_memory;

    if (at >= start && at + size <= start + 0x43000)
        return (uint8_t *)(uintptr_t)at;
    return VirtualAlloc((void *)(uintptr_t)at, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);     /* for the tests */
}

FILE *os_fopen(const char *path, const char *mode)      /* the path in UTF-8; and no changes to line ends */
{
    wchar_t wide[1024], how[8];
    size_t n = strcspn(mode, "b");

    if (!MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, SDL_arraysize(wide))
        || !MultiByteToWideChar(CP_UTF8, 0, mode, -1, how, SDL_arraysize(how) - 1))
        return NULL;
    if (!mode[n])
        wcscat(how, L"b");
    return _wfopen(wide, how);
}

/* A program with a window has no console, but it may have been started from one. */
void os_console(void)
{
    DWORD mode;

    if ((_get_osfhandle(1) == -1 || _get_osfhandle(1) == -2) && AttachConsole(ATTACH_PARENT_PROCESS)) {
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    if (GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode)) {
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
}

bool os_terminal(void) { return _isatty(1); }

void os_exit(int code)
{
    fflush(NULL);
    TerminateProcess(GetCurrentProcess(), (UINT)code);
    for (;;)
        ;
}
#else
#include <sys/mman.h>
#include <unistd.h>

uint8_t *os_memory(uint32_t at, uint32_t size)
{
    void *p = mmap((void *)at, (size + 4095) & ~4095u, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);

    return p == (void *)at ? p : NULL;
}

FILE *os_fopen(const char *path, const char *mode) { return fopen(path, mode); }
void os_console(void) { setvbuf(stdout, NULL, _IOLBF, 0); }
bool os_terminal(void) { return isatty(STDOUT_FILENO); }

void os_exit(int code)
{
    fflush(NULL);
    _exit(code);
}
#endif
