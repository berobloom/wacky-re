/* data.c: the game's data, out of the player's WW.EXE.
 *
 * The source has the game's code; its tables and texts are only in the program file. WW.EXE is an LE
 * program behind the DOS/4GW extender (findings/executables.md). Its second object is the data: it goes
 * to 0x60000, where the game has it, and port/game.ld gives each variable of the source its address. */
#include <string.h>
#include <sys/mman.h>

#include "port.h"

/* linear 0 under DOS/4GW, the PC's interrupt table: what the game gets through a NULL kart surface
 * (0x130 bytes at most, struct surf). Read from the original under DOSBox-X. */
#define F 0xf000ca60u
unsigned int null_page[0x140 / 4] = {
    F, 0x0070000e, 0x0070000e, 0x0070000e, 0x0070000e, 0xf000ff54, F, F,
    0x0c5d111c, 0x0c5d1120, 0xf000ff55, 0xf000ce80, 0xf000ce80, 0xf000ce80, 0xf000cce0, 0x0c5d1138,
    0xc00000ee, 0xf000cb20, 0xf000cb40, 0xf000cf60, 0xf000cb80, 0x0c5d12cc, 0xf000cfc0, 0xf000cbc0,
    0xf000cd00, 0xf000cc60, 0xf000cbe0, 0x0c5d1168, 0xf000cc00, 0xf000c958, F, 0xc00005e9,
    0xf000d0e0, 0xf000d100, 0xf000dac8, 0x0c5d1f64, 0x0c5d118c, 0xf000d120, 0xf000d140, 0xf000d160,
    0xf000d180, 0xf000d1a0, 0xf000d240, F, F, F, 0x072f0118, 0xf000d220,
    0x00d1e0ea, F & 0xffff00ff, F, 0xc4020010, F, F, F, F, F, F, F, F, F, F, F, F,
    F, 0xf000cf80, F, 0xc00001e9, F, F, 0xf000cfa0, F, F, F, F, 0xf000d280, F, F, F, F,
};
#undef F

static uint32_t u16(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8; }
static uint32_t u32(const uint8_t *p) { return u16(p) | u16(p + 2) << 16; }

/* the LE header; *mz is the start of the program it belongs to, which its file offsets count from */
static const uint8_t *find_le(const uint8_t *file, size_t size, const uint8_t **mz)
{
    for (size_t at = 0; at + 0x40 < size; at += 2) {
        size_t le;

        if (memcmp(file + at, "MZ", 2))
            continue;
        le = at + u32(file + at + 0x3c);
        if (le > at && le + 0xb0 < size && !memcmp(file + le, "LE", 2)) {
            *mz = file + at;
            return file + le;
        }
    }
    return NULL;
}

static bool wrong(const char *path, const char *what)
{
    return SDL_SetError("%s is not WW.EXE of Wacky Wheels 1.1 (%s)", path, what);
}

static bool load(const char *path, const uint8_t *file, size_t size)
{
    const uint8_t *mz, *le = find_le(file, size, &mz), *end = file + size;
    const uint8_t *objects, *pages, *fixup_pages, *fixups;
    uint32_t page_size, last_page, first, count, base[2];
    uint8_t *data;

    if (!le)
        return wrong(path, "no LE header");
    objects = le + u32(le + 0x40);
    pages = le + u32(le + 0x48);
    fixup_pages = le + u32(le + 0x68);
    fixups = le + u32(le + 0x6c);
    page_size = u32(le + 0x28);
    last_page = u32(le + 0x14);
    if (u32(le + 0x44) != 2 || page_size != 4096 || objects + 48 > end)
        return wrong(path, "other objects");
    base[0] = u32(objects + 4);
    base[1] = u32(objects + 24 + 4);
    first = u32(objects + 24 + 12);
    count = u32(objects + 24 + 16);
    if (base[1] != DATA_BASE || u32(objects + 24) != DATA_SIZE || count > (DATA_SIZE + 4095) / 4096)
        return wrong(path, "another size of data");
    if (pages + 4 * (first + count) > end || fixup_pages + 4 * (first + count) > end)
        return wrong(path, "cut off");

    data = mmap((void *)DATA_BASE, (DATA_SIZE + 4095) & ~4095u, PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (data != (uint8_t *)DATA_BASE)
        return SDL_SetError("The memory at 0x60000 is not free, and the game's data has to be there");
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t *entry = pages + 4 * (first + i - 1);
        uint32_t number = (uint32_t)entry[0] << 16 | (uint32_t)entry[1] << 8 | entry[2];
        const uint8_t *page = mz + u32(le + 0x80) + (number - 1) * page_size;
        uint32_t n = first + i == last_page ? u32(le + 0x2c) : page_size;

        n = SDL_min(n, DATA_SIZE - i * page_size);
        if (page + n > end)
            return wrong(path, "cut off");
        memcpy(data + i * page_size, page, n);
    }
    /* The pointers in the data. A record: kind, flags, the place in the page (or a count, and the places at
     * the end), the object, the offset in it. The pages are all there already: a pointer can lie across two. */
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t *p = fixups + u32(fixup_pages + 4 * (first + i - 1));
        const uint8_t *stop = fixups + u32(fixup_pages + 4 * (first + i));

        if (stop + 8 > end)
            return wrong(path, "cut off");
        while (p < stop) {
            uint32_t kind = p[0], flags = p[1], n = 1, object, offset;
            const uint8_t *places = p + 2;

            if (kind & 0x20) {
                n = p[2];
                p += 3;
            } else
                p += 4;
            object = flags & 0x40 ? u16(p) : p[0];
            p += flags & 0x40 ? 2 : 1;
            offset = flags & 0x10 ? u32(p) : u16(p);
            p += flags & 0x10 ? 4 : 2;
            if ((kind & 0x0f) != 7 || flags & 3 || object < 1 || object > 2)
                return wrong(path, "another kind of fixup");
            if (kind & 0x20) {
                places = p;
                p += 2 * n;
            }
            for (; n; n--, places += 2) {
                int32_t at = (int32_t)(i * page_size) + (int16_t)u16(places);
                uint32_t value = base[object - 1] + offset;

                if (at >= 0 && at + 4 <= (int32_t)DATA_SIZE)
                    memcpy(data + at, &value, 4);
            }
        }
    }
    return true;
}

bool data_load_exe(const char *path)
{
    size_t size;
    uint8_t *file = SDL_LoadFile(path, &size);
    bool ok = file && load(path, file, size);

    SDL_free(file);
    return ok;
}
