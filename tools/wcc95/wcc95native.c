/* wcc95native.c: run Watcom 9.5b's WCC386 (BIN/WCC386.EXE) directly on the CPU of an x86 Linux machine.
 *
 *   build: gcc -m32 -O2 -fno-stack-protector -fno-pic -no-pie -Wl,-Ttext-segment=0x60000000 \
 *              tools/wcc95/wcc95native.c -o .work/wcc95native
 *   usage: wcc95native --exe WCC386.EXE [--root DIR] [--drive L=DIR]... [--seconds N] -- ARGS...
 *
 * The same machine as tools/wcc95/wcc95emu.py (read its header first; the DOS answers here are copied from
 * it, and the OBJ must come out byte for byte the same), without the CPU emulation. The image wants linear
 * addresses from 0 up, which Linux does not let a process map, so CS/DS/ES/SS are LDT selectors whose base is
 * ARENA. `int 21h` and `int 31h` are not callable from user mode: they fault with SIGSEGV, and the handler
 * answers them and steps over the instruction. Loads of selectors that do not exist here (the extender's GDT
 * ones, SS with RPL 0) fault too and are given the flat data selector.
 *
 * The register allocator, seen and nudged (findings/compiler.md "Register allocator: routines"):
 *   --ra-out FILE            every list SortConflicts gets, before the sort: a line `pass N`, then per conflict
 *                            `position savings temp-id symbol-handle name-class source-line` (line with -d1)
 *   --ra PASS:POS:DELTA,...  add DELTA to the savings (weighted use count) of the conflict at POS of list PASS
 *   --slot-out FILE          the list the stack-slot sort gets: `pass N`, then per name `id size symbol usage flags`
 *   --slot-log FILE          the same with the rough sorts before it, in wcc95slots.py's log format, for slotsearch.py: 0.03 s
 *                            instead of 2.4 s (sites ROUGHSORT, PASS and POST; no ALLOC, SETLOC, IDSORT or LOC lines)
 * One compile of a file with one function body in it has only that function's passes.
 */
#define _GNU_SOURCE
#include <asm/ldt.h>
#include <ctype.h>
#include <dirent.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <limits.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/ucontext.h>
#include <time.h>
#include <unistd.h>

#define P3_AT      0x2C524u
#define IMG_SIZE   0x6CE96u
#define ENTRY_OFF  0x5E5F0u
#define BASE       0x1000u
#define ENV_AT     0x400u
#define MEM_SIZE   0x1F00000u
#define HEAP_END   0x1E00000u
#define STACK_TOP  0x1EF0000u
#define CODE_SEL   0x0Fu            /* LDT 1, RPL 3 */
#define DATA_SEL   0x17u            /* LDT 2, RPL 3 */
#define PSP_SEL    0x24u            /* LDT 4: base 0 */
#define ENV_SEL    0x2Fu            /* LDT 5: base ENV_AT */

static uint8_t *mem;
static char root[PATH_MAX], drives[26][PATH_MAX];
static uint32_t heap = 0x710000, dta_ptr;
static int fds[256], next_handle = 5;
static struct { char **hit; int n, i; } finds[256];
static int nfinds;
static unsigned short host_gs, host_fs;
static char out[1 << 20];
static size_t nout;
static FILE *ra_out;
static struct { int step; unsigned id; } sf[64];
static int nsf, sched_step;
static FILE *sched_out;
static FILE *slot_out, *slot_log;

static void die(const char *what, greg_t *g)
{
    dprintf(2, "wcc95native: %s at image +%#x eax=%#x ebx=%#x ecx=%#x edx=%#x\n", what,
            (unsigned)g[REG_EIP] - BASE, (unsigned)g[REG_EAX], (unsigned)g[REG_EBX], (unsigned)g[REG_ECX],
            (unsigned)g[REG_EDX]);
    _exit(98);
}

static void *at(uint32_t a, uint32_t n, greg_t *g)
{
    if (a > MEM_SIZE || n > MEM_SIZE - a) die("DOS call with a pointer outside memory", g);
    return mem + a;
}

/* DOS path -> host path, any case; 0 when a component is missing (the last may be new with CREATE) */
static int host(const char *p, int create, char *dst)
{
    char part[PATH_MAX], cur[PATH_MAX];
    const char *base = root;
    if (p[0] && p[1] == ':') {
        int d = toupper((unsigned char)p[0]) - 'A';
        if (d >= 0 && d < 26 && drives[d][0]) base = drives[d];
        p += 2;
    }
    strcpy(cur, base);
    while (*p) {
        size_t n = strcspn(p, "\\/");
        int last;
        if (n >= sizeof part) return 0;
        memcpy(part, p, n); part[n] = 0;
        p += n;
        p += strspn(p, "\\/");
        last = !*p;
        if (!n || !strcmp(part, ".")) continue;
        if (!strcmp(part, "..")) {
            if (strcmp(cur, base)) *strrchr(cur, '/') = 0;
            continue;
        }
        DIR *dir = opendir(cur);
        struct dirent *e;
        int hit = 0;
        if (!dir) return 0;
        if (strlen(cur) + n + 2 >= sizeof cur) { closedir(dir); return 0; }
        while ((e = readdir(dir)))
            if (!strcasecmp(e->d_name, part)) { strcat(cur, "/"); strcat(cur, e->d_name); hit = 1; break; }
        closedir(dir);
        if (!hit) {
            if (!create || !last) return 0;
            strcat(cur, "/"); strcat(cur, part);
        }
    }
    strcpy(dst, cur);
    return 1;
}

static int isfile(const char *p) { struct stat s; return !stat(p, &s) && S_ISREG(s.st_mode); }

static void fill_dta(uint8_t *d, const char *path)
{
    struct stat s;
    struct tm t;
    const char *n = strrchr(path, '/') + 1;
    uint16_t ft, fd;
    uint32_t size;
    int i;
    memset(&s, 0, sizeof s);
    stat(path, &s);
    localtime_r(&s.st_mtime, &t);
    ft = t.tm_hour << 11 | t.tm_min << 5 | t.tm_sec / 2;
    fd = (t.tm_year - 80) << 9 | (t.tm_mon + 1) << 5 | t.tm_mday;
    size = S_ISDIR(s.st_mode) ? 0 : s.st_size;
    d[0x15] = S_ISDIR(s.st_mode) ? 0x10 : 0x20;
    memcpy(d + 0x16, &ft, 2); memcpy(d + 0x18, &fd, 2); memcpy(d + 0x1a, &size, 4);
    for (i = 0; i < 12 && n[i]; i++) d[0x1e + i] = toupper((unsigned char)n[i]);
    d[0x1e + i] = 0;
}

static int by_name(const void *a, const void *b) { return strcmp(*(char **)a, *(char **)b); }

static void dos(greg_t *g)
{
#define EAX g[REG_EAX]
#define EBX g[REG_EBX]
#define ECX g[REG_ECX]
#define EDX g[REG_EDX]
#define ESI g[REG_ESI]
#define EDI g[REG_EDI]
#define OK  (g[REG_EFL] &= ~1)
#define ERR(c) do { EAX = (c); g[REG_EFL] |= 1; return; } while (0)
#define STR(a) ((const char *)at((a), 260, g))
    unsigned ah = (unsigned)EAX >> 8 & 0xff, al = EAX & 0xff, h = EBX & 0xff, n = ECX;
    char p[PATH_MAX];
    long r;
    if ((EBX & 0xffff) > 255) h = 255;
    switch (ah) {
    case 0x30: EAX = 0x030A; break;
    case 0x19: EAX = 3; break;
    case 0x1A: dta_ptr = EDX; break;
    case 0x2A: EAX = (EAX & ~0xff) | 3; ECX = (ECX & ~0xffff) | 12 << 8; EDX = (EDX & ~0xffff) | 6 << 8 | 1; break;
    case 0x2C: ECX = (ECX & ~0xffff) | 12 << 8; EDX &= ~0xffff; break;
    case 0x3B: case 0x4A: case 0x25: case 0x05: break;
    case 0x3C:
        if (!host(STR(EDX), 1, p) || next_handle > 254 || (r = open(p, O_RDWR | O_CREAT | O_TRUNC, 0644)) < 0) ERR(3);
        fds[next_handle] = r; EAX = next_handle++; break;
    case 0x3D:
        if (!host(STR(EDX), 0, p) || !isfile(p)) ERR(2);
        if (next_handle > 254 || (r = open(p, al & 3 ? O_RDWR : O_RDONLY)) < 0) die("cannot open a file", g);
        fds[next_handle] = r; EAX = next_handle++; break;
    case 0x3E: if (fds[h] > 0) { close(fds[h]); fds[h] = 0; } break;
    case 0x3F:
        if (h && fds[h] <= 0) ERR(6);
        r = 0;
        if (h) {
            uint8_t *d = at(EDX, n, g);
            long k;
            while (r < (long)n && (k = read(fds[h], d + r, n - r)) > 0) r += k;
        }
        EAX = r; break;
    case 0x40: {
        uint8_t *d = at(EDX, n, g);
        if (h == 1 || h == 2) {
            if (n > sizeof out - nout) die("too much console output", g);
            memcpy(out + nout, d, n); nout += n;
        } else if (fds[h] <= 0) ERR(6);
        else if (n) { if (write(fds[h], d, n) != (long)n) die("short write", g); }
        else if (ftruncate(fds[h], lseek(fds[h], 0, SEEK_CUR))) die("cannot truncate", g);
        EAX = n; break; }
    case 0x41: if (!host(STR(EDX), 0, p) || !isfile(p)) ERR(2); unlink(p); break;
    case 0x42:
        if (fds[h] <= 0) ERR(6);
        r = lseek(fds[h], (int32_t)((uint32_t)ECX << 16 | (EDX & 0xffff)), al);
        if (r < 0) die("bad seek", g);
        EAX = r; EDX = (EDX & ~0xffff) | (r >> 16 & 0xffff); break;
    case 0x43:
        if (al & 1) break;
        if (!host(STR(EDX), 0, p) || !isfile(p)) ERR(2);
        EAX = 0x20; break;
    case 0x44:
        if (al == 0) EDX = (EBX & 0xffff) <= 2 ? 0x80 : 0;
        else if (al != 1) ERR(1);
        break;
    case 0x47: memcpy(at(EBX, 2, g), ".", 2); break;
    case 0x4E: {
        uint8_t *d = at(dta_ptr ? dta_ptr : (uint32_t)EBX, 0x2b, g);
        char pat[300], *name, dir[PATH_MAX], full[PATH_MAX * 2];
        int i, minus = -1;
        struct dirent *e;
        struct stat s;
        DIR *dp;
        snprintf(pat, sizeof pat, "%s", STR(EDX));
        for (i = 0; pat[i]; i++) pat[i] = pat[i] == '/' ? '\\' : toupper((unsigned char)pat[i]);
        name = strrchr(pat, '\\');
        if (name) { *name++ = 0; i = *pat ? host(pat, 0, dir) : (strcpy(dir, root), 1); }
        else { name = pat; strcpy(dir, root); i = 1; }
        if (nfinds >= 255) die("too many searches", g);
        nfinds++;
        if (i && (dp = opendir(dir))) {
            while ((e = readdir(dp))) {
                char up[300];
                int k;
                if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
                for (k = 0; e->d_name[k]; k++) up[k] = toupper((unsigned char)e->d_name[k]);
                up[k] = 0;
                if (fnmatch(name, up, FNM_NOESCAPE)) continue;
                snprintf(full, sizeof full, "%s/%s", dir, e->d_name);
                if (!(ECX & 0x10) && (stat(full, &s) || !S_ISREG(s.st_mode))) continue;
                finds[nfinds].hit = realloc(finds[nfinds].hit, (finds[nfinds].n + 1) * sizeof(char *));
                finds[nfinds].hit[finds[nfinds].n++] = strdup(full);
            }
            closedir(dp);
        }
        if (!finds[nfinds].n) { nfinds--; memcpy(d, &minus, 4); ERR(2); }
        qsort(finds[nfinds].hit, finds[nfinds].n, sizeof(char *), by_name);
        memcpy(d, &nfinds, 4);
        fill_dta(d, finds[nfinds].hit[0]); finds[nfinds].i = 1;
        break; }
    case 0x4F: {
        uint8_t *d = at(dta_ptr ? dta_ptr : (uint32_t)EDX, 0x2b, g);
        int k;
        memcpy(&k, d, 4);
        if (al) break;
        if (k < 1 || k > nfinds || finds[k].i >= finds[k].n) ERR(18);
        fill_dta(d, finds[k].hit[finds[k].i++]);
        break; }
    case 0x62: EBX = (EBX & ~0xffff) | PSP_SEL; break;
    case 0x67: ERR(1);
    case 0x06: EAX = 0xFF; break;
    case 0x08: *(uint8_t *)at(EDX & 0xffff, 1, g) = 3; break;
    case 0x35: mem[0xF00] = 0xCF; g[REG_ES] = DATA_SEL; EBX = 0xF00; break;
    case 0x37: EBX = 0; break;
    case 0xED: EAX = 0; break;
    case 0xFF: EAX = 1; break;
    case 0x4C: {
        size_t i, k = 0;
        if (ra_out) fclose(ra_out);
        if (sched_out) fclose(sched_out);
        if (slot_out) fclose(slot_out);
        if (slot_log) fclose(slot_log);
        for (i = 0; i < nout; i++) if (out[i] != '\r') out[k++] = out[i];
        if (write(1, out, k) != (long)k) _exit(97);
        dprintf(2, "exit %u\n", al);
        _exit(al); }
    default: die("int 21h function not emulated", g);
    }
    OK;
}

static void dpmi(greg_t *g)
{
    unsigned ax = EAX & 0xffff;
    if (ax == 0x0500) {
        uint32_t size = 0x00F00000;
        EDX = 0x000F; EAX = 0;
        memcpy(at(g[REG_EDI], 4, g), &size, 4);
        OK;
    } else if (ax == 0x0501) {
        uint32_t n = (uint32_t)EBX << 16 | (ECX & 0xffff), a = (heap + 15) & ~15u;
        if (!n || n > HEAP_END || a + n > HEAP_END) { g[REG_EFL] |= 1; return; }
        heap = a + n;
        EBX = a >> 16; ECX = a & 0xffff;
        OK;
    } else die("DPMI function not emulated", g);
}

/* a faulting segment register load: give it the flat data selector and step over it */
static int seg_load(greg_t *g)
{
    static const int reg[8] = { REG_ES, -1, REG_SS, REG_DS, REG_FS, REG_GS, -1, -1 };
    uint8_t *b = mem + g[REG_EIP];
    int pre = b[0] == 0x66, op = b[pre];
    if (op == 0x8E && b[pre + 1] >> 6 == 3 && reg[b[pre + 1] >> 3 & 7] >= 0) {
        g[reg[b[pre + 1] >> 3 & 7]] = DATA_SEL;
        g[REG_EIP] += 2 + pre;
        return 1;
    }
    if (!pre && (op == 0x07 || op == 0x17 || op == 0x1F)) {       /* pop es/ss/ds */
        g[op == 0x07 ? REG_ES : op == 0x17 ? REG_SS : REG_DS] = DATA_SEL;
        g[REG_ESP] += 4; g[REG_UESP] += 4;
        g[REG_EIP] += 1;
        return 1;
    }
    return 0;
}

#define SORT_CALL 0x44AC3u          /* SortConflicts' `call SortList`: EAX = the list */
static struct { int pass, pos, delta; } ra[64];
static int nra, ra_pass;

/* ScheduleIns (Open Watcom's bld/cg/c/inssched.c): fills a block from its end; each step takes the ready instruction
 * with the least stall cost, then the greatest height, the most stallable, the last in the source */
#define SCHED_COST 0x3190Fu         /* `mov [ebp-14h],eax`: EAX = the stall cost of candidate ECX */
#define SCHED_PICK 0x31984u         /* `test esi,esi`: ESI = the choice, EDI = the ready list */
static uint32_t d32(uint32_t a, greg_t *g) { uint32_t v; memcpy(&v, at(a, 4, g), 4); return v; }

static void dag_line(const char *what, uint32_t d, int cost, greg_t *g)
{
    uint32_t ins = d32(d + 4, g);
    fprintf(sched_out, "%s %d id %u op %u line %u cost %d height %u stallable %u\n", what, sched_step,
            *(uint16_t *)at(ins + 0x34, 2, g), mem[ins + 0x22], *(uint16_t *)at(ins + 0x20, 2, g), cost,
            *(uint16_t *)at(d + 0x14, 2, g), mem[d + 0x10]);
}

static void on_cost(greg_t *g)
{
    if (sched_out) dag_line("ready", ECX, (int)EAX, g);
    memcpy(at(g[REG_EBP] - 0x14, 4, g), &EAX, 4);
    g[REG_EIP] = SCHED_COST + 3;
}

static void on_pick(greg_t *g)
{
    uint32_t d;
    int k;
    for (k = 0; k < nsf; k++)
        if (sf[k].step == sched_step)
            for (d = EDI; d; d = d32(d + 0xc, g))
                if (!(mem[d + 0x11] & 1) && *(uint16_t *)at(d32(d + 4, g) + 0x34, 2, g) == sf[k].id) { ESI = d; break; }
    if (sched_out && ESI) dag_line("pick", ESI, (int)d32(g[REG_EBP] - 0x10, g), g);
    sched_step++;
    if (ESI) g[REG_EFL] &= ~0x40; else g[REG_EFL] |= 0x40;
    g[REG_EIP] = SCHED_PICK + 2;
}

static void on_sort(greg_t *g)
{
    uint32_t c = EAX, disp;
    int pos, k;
    if (ra_out) fprintf(ra_out, "pass %d\n", ra_pass);
    for (pos = 0; c && pos < 100000; pos++, c = d32(c, g)) {
        uint32_t sav = d32(c + 0x14, g), name = d32(c + 8, g), blk = d32(c + 0xc, g), ins;
        for (k = 0; k < nra; k++)
            if (ra[k].pass == ra_pass && ra[k].pos == pos) {
                sav = (int32_t)sav + ra[k].delta < 0 ? 0 : sav + ra[k].delta;
                memcpy(at(c + 0x14, 4, g), &sav, 4);
            }
        if (!ra_out) continue;
        ins = blk ? d32(blk + 4, g) : 0;
        fprintf(ra_out, "%d %u %u %u %u %u\n", pos, sav, name ? *(uint16_t *)at(name + 0x24, 2, g) : 0,
                name ? d32(name + 0x14, g) : 0, name ? mem[name + 4] : 0, ins ? *(uint16_t *)at(ins + 0x20, 2, g) : 0);
    }
    ra_pass++;
    memcpy(&disp, mem + SORT_CALL + 1, 4);          /* the call the int3 stands on */
    g[REG_ESP] -= 4; g[REG_UESP] -= 4;
    { uint32_t ret = SORT_CALL + 5; memcpy(at(g[REG_UESP], 4, g), &ret, 4); }
    g[REG_EIP] = SORT_CALL + 5 + disp;
}

/* AssignOtherLocals' `call SortList`: the names that may get a stack slot, before the size sort (findings/compiler.md
 * "Stack slots"). A line `pass N`, then per name `id size symbol usage flags` */
#define SLOT_SORT 0x3E674u
static void on_slot(greg_t *g)
{
    static int pass;
    uint32_t t;
    int32_t rel;
    fprintf(slot_out, "pass %d\n", ++pass);
    for (t = EAX; t; t = d32(t, g))
        fprintf(slot_out, "%u %u %u %u %u\n", *(uint16_t *)at(t + 0x24, 2, g), d32(t + 8, g), d32(t + 0x14, g),
                *(uint16_t *)at(t + 0x18, 2, g), *(uint16_t *)at(t + 0x2c, 2, g));
    memcpy(&rel, mem + SLOT_SORT + 1, 4);                       /* do the call the breakpoint replaced */
    g[REG_ESP] -= 4; g[REG_UESP] -= 4;
    t = SLOT_SORT + 5;
    memcpy(at(g[REG_UESP], 4, g), &t, 4);
    g[REG_EIP] = SLOT_SORT + 5 + rel;
}

/* --slot-log: the calls of SortList in RoughSortTemps and AssignOtherLocals. After the second one the list is walked again
 * at the instruction behind the call, whose bytes are put back for good each time and armed again at the next call */
#define ROUGH_SORT 0x2DFA4u
static uint8_t slot_after[2];
static uint32_t slot_site[2] = {ROUGH_SORT, SLOT_SORT};
static void slot_walk(uint32_t t, const char *tag, greg_t *g)
{
    for (; t; t = d32(t, g)) {
        uint32_t c = d32(t + 0xc, g);
        fprintf(slot_log, "  %s n%x sz%u us%02x fl%02x%02x id%u sym%x off%d blk%d loc%d", tag, t, d32(t + 8, g), mem[t + 0x18], mem[t + 0x2d],
                mem[t + 0x2c], d32(t + 0x24, g), d32(t + 0x14, g), (int32_t)d32(t + 0x10, g), *(int16_t *)at(t + 0x28, 2, g), (int32_t)d32(t + 0x20, g));
        if (c > 0x710000 && c < 0x1E00000) fprintf(slot_log, " s%d", (int32_t)d32(c + 0x14, g));
        fprintf(slot_log, "\n");
    }
}
static int on_slotlog(greg_t *g)
{
    static int pass;
    int k;
    for (k = 0; k < 2; k++) {
        uint32_t at_ = slot_site[k], t = at_ + 5;
        int32_t rel;
        if (g[REG_EIP] == at_ + 1) {
            if (k) fprintf(slot_log, "PASS %d\n", ++pass); else fprintf(slot_log, "  ROUGHSORT\n");
            slot_walk(EAX, k ? "PRE " : "RPRE", g);
            slot_after[k] = mem[t]; mem[t] = 0xCC;
            memcpy(&rel, mem + at_ + 1, 4);
            g[REG_ESP] -= 4; g[REG_UESP] -= 4;
            memcpy(at(g[REG_UESP], 4, g), &t, 4);
            g[REG_EIP] = at_ + 5 + rel;
            return 1;
        }
        if (g[REG_EIP] == t + 1) {
            slot_walk(EAX, k ? "POST" : "RPOST", g);
            if (k) fprintf(slot_log, "END %d\n", pass);
            mem[t] = slot_after[k]; g[REG_EIP] = t;
            return 1;
        }
    }
    return 0;
}

static void on_segv(int sig, siginfo_t *si, void *ctx)
{
    greg_t *g = ((ucontext_t *)ctx)->uc_mcontext.gregs;
    uint8_t *b;
    __asm__ volatile("movw %0,%%gs" : : "m"(host_gs));            /* libc's TLS, whatever the image loaded */
    __asm__ volatile("movw %0,%%fs" : : "m"(host_fs));
    if ((g[REG_CS] & 0xffff) != CODE_SEL) { dprintf(2, "wcc95native: fault in the runner itself\n"); _exit(99); }
    if ((uint32_t)g[REG_EIP] >= MEM_SIZE - 8) die("jump out of memory", g);
    if (sig == SIGTRAP && (nra || ra_out) && g[REG_EIP] == SORT_CALL + 1) { on_sort(g); return; }
    if (sig == SIGTRAP && (nsf || sched_out) && g[REG_EIP] == SCHED_PICK + 1) { on_pick(g); return; }
    if (sig == SIGTRAP && slot_out && g[REG_EIP] == SLOT_SORT + 1) { on_slot(g); return; }
    if (sig == SIGTRAP && slot_log && on_slotlog(g)) return;
    if (sig == SIGTRAP && sched_out && g[REG_EIP] == SCHED_COST + 1) { on_cost(g); return; }
    b = mem + g[REG_EIP];
    if (sig == SIGSEGV && b[0] == 0xCD && (b[1] == 0x21 || b[1] == 0x31)) {
        if (b[1] == 0x21) dos(g); else dpmi(g);
        g[REG_EIP] += 2;
    } else if (sig == SIGSEGV && (b[0] == 0xFA || b[0] == 0xFB)) g[REG_EIP] += 1;      /* cli, sti */
    else if (!(sig == SIGSEGV && seg_load(g))) {
        dprintf(2, "wcc95native: signal %d, code %02x %02x %02x %02x, address %#x\n", sig, b[0], b[1], b[2], b[3],
                (unsigned)si->si_addr);
        die("unexpected fault", g);
    }
    (void)si;
}

static void on_alarm(int sig) { (void)sig; if (write(2, "wcc95native: did not exit (timeout)\n", 36)) _exit(96); _exit(96); }

static void ldt(int n, uint32_t base, int code)
{
    struct user_desc d;
    memset(&d, 0, sizeof d);
    d.entry_number = n; d.base_addr = base; d.limit = (MEM_SIZE >> 12) - 1;
    d.seg_32bit = 1; d.limit_in_pages = 1; d.useable = 1; d.contents = code ? 2 : 0;
    if (syscall(SYS_modify_ldt, 0x11, &d, sizeof d)) { perror("modify_ldt"); exit(95); }
}

int main(int argc, char **argv)
{
    static const char env[] = "WATCOM=C:\\\0INCLUDE=C:\\H\0PATH=C:\\BIN;C:\\BINB\0";
    const char *exe = 0;
    unsigned seconds = 300, i;
    size_t n = 0;
    struct sigaction sa;
    stack_t ss;
    FILE *f;
    if (argc == 2 && !strcmp(argv[1], "--probe")) {       /* can this machine run it at all? */
        ldt(1, 0, 1);
        return 0;
    }
    if (!realpath(".", root)) return 95;
    for (i = 1; i < (unsigned)argc && strcmp(argv[i], "--"); i += 2) {
        if (i + 1 >= (unsigned)argc) { fprintf(stderr, "%s needs a value\n", argv[i]); return 95; }
        if (!strcmp(argv[i], "--exe")) exe = argv[i + 1];
        else if (!strcmp(argv[i], "--ra-out")) { if (!(ra_out = fopen(argv[i + 1], "w"))) { perror(argv[i + 1]); return 95; } }
        else if (!strcmp(argv[i], "--slot-out")) { if (!(slot_out = fopen(argv[i + 1], "w"))) { perror(argv[i + 1]); return 95; } }
        else if (!strcmp(argv[i], "--slot-log")) { if (!(slot_log = fopen(argv[i + 1], "w"))) { perror(argv[i + 1]); return 95; } }
        else if (!strcmp(argv[i], "--sched-out")) { if (!(sched_out = fopen(argv[i + 1], "w"))) { perror(argv[i + 1]); return 95; } }
        else if (!strcmp(argv[i], "--sched")) {         /* STEP:ID,...: at that step take the instruction with that id */
            char *q = argv[i + 1];
            int used;
            while (nsf < 64 && sscanf(q, "%d:%u%n", &sf[nsf].step, &sf[nsf].id, &used) == 2) {
                nsf++; q += used;
                if (*q == ',') q++;
            }
            if (*q) { fprintf(stderr, "bad --sched: %s\n", q); return 95; }
        }
        else if (!strcmp(argv[i], "--ra")) {
            char *q = argv[i + 1];
            int used;
            while (nra < 64 && sscanf(q, "%d:%d:%d%n", &ra[nra].pass, &ra[nra].pos, &ra[nra].delta, &used) == 3) {
                nra++; q += used;
                if (*q == ',') q++;
            }
            if (*q) { fprintf(stderr, "bad --ra: %s\n", q); return 95; }
        }
        else if (!strcmp(argv[i], "--seconds")) seconds = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--root")) { if (!realpath(argv[i + 1], root)) { perror(argv[i + 1]); return 95; } }
        else if (!strcmp(argv[i], "--drive") && isalpha((unsigned char)argv[i + 1][0]) && argv[i + 1][1] == '=') {
            if (!realpath(argv[i + 1] + 2, drives[toupper((unsigned char)argv[i + 1][0]) - 'A'])) { perror(argv[i + 1]); return 95; }
        } else { fprintf(stderr, "unknown option %s\n", argv[i]); return 95; }
    }
    if (!exe) { fprintf(stderr, "usage: wcc95native --exe WCC386.EXE [--root DIR] [--drive L=DIR] -- ARGS\n"); return 95; }
    mem = mmap(0, MEM_SIZE, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED) { perror("mmap"); return 95; }
    if (!(f = fopen(exe, "rb"))) { perror(exe); return 95; }
    { char sig[2]; if (fseek(f, P3_AT, SEEK_SET) || fread(sig, 1, 2, f) != 2 || memcmp(sig, "P3", 2)) {
        fprintf(stderr, "%s is not 9.5b's WCC386.EXE\n", exe); return 95; } }
    if (fseek(f, P3_AT + 0x200, SEEK_SET) || !fread(mem + BASE, 1, IMG_SIZE, f)) { perror(exe); return 95; }
    fclose(f);
    if (nra || ra_out) {
        if (mem[SORT_CALL] != 0xE8) { fprintf(stderr, "no call at SortConflicts' SortList site\n"); return 95; }
        mem[SORT_CALL] = 0xCC;
    }
    if (slot_out && slot_log) { fprintf(stderr, "--slot-out or --slot-log, not both\n"); return 95; }
    if (slot_out) mem[SLOT_SORT] = 0xCC;
    if (slot_log) {
        if (mem[ROUGH_SORT] != 0xE8 || mem[SLOT_SORT] != 0xE8) { fprintf(stderr, "no SortList calls where they should be\n"); return 95; }
        mem[ROUGH_SORT] = mem[SLOT_SORT] = 0xCC;
    }
    if (nsf || sched_out) {
        if (memcmp(mem + SCHED_PICK, "\x85\xf6", 2) || memcmp(mem + SCHED_COST, "\x89\x45\xec", 3)) {
            fprintf(stderr, "ScheduleIns is not where it should be\n"); return 95; }
        mem[SCHED_PICK] = 0xCC;
        if (sched_out) mem[SCHED_COST] = 0xCC;
    }
    memcpy(mem, "\xcd\x21", 2);
    *(uint16_t *)(mem + 0x2C) = ENV_SEL;
    for (i++; i < (unsigned)argc; i++) {
        size_t k = strlen(argv[i]);
        if (n + k + 1 > 255) { fprintf(stderr, "command line too long\n"); return 95; }
        if (n) mem[0x81 + n++] = ' ';
        memcpy(mem + 0x81 + n, argv[i], k); n += k;
    }
    mem[0x80] = n;
    memcpy(mem + ENV_AT, env, sizeof env);
    ldt(1, (uint32_t)mem, 1);
    for (i = 2; i < 64; i++) ldt(i, (uint32_t)mem + (i == ENV_SEL >> 3 ? ENV_AT : 0), 0);
    __asm__("movw %%gs,%0" : "=m"(host_gs));
    __asm__("movw %%fs,%0" : "=m"(host_fs));
    ss.ss_sp = malloc(1 << 20); ss.ss_size = 1 << 20; ss.ss_flags = 0;
    sigaltstack(&ss, 0);
    memset(&sa, 0, sizeof sa);
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sa.sa_sigaction = on_segv;
    sigfillset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, 0); sigaction(SIGILL, &sa, 0); sigaction(SIGFPE, &sa, 0); sigaction(SIGBUS, &sa, 0);
    sigaction(SIGTRAP, &sa, 0);
    signal(SIGALRM, on_alarm);
    alarm(seconds);
    __asm__ volatile(
        "movw %w0,%%ds\n\tmovw %w0,%%es\n\tmovw %w0,%%fs\n\tmovw %w0,%%gs\n\t"
        "movw %w0,%%ss\n\tmovl %1,%%esp\n\t"
        "pushl $0x202\n\tpopfl\n\t"
        "pushl %2\n\tpushl %3\n\t"
        "xorl %%eax,%%eax\n\txorl %%ebx,%%ebx\n\txorl %%ecx,%%ecx\n\txorl %%edx,%%edx\n\t"
        "xorl %%esi,%%esi\n\txorl %%edi,%%edi\n\txorl %%ebp,%%ebp\n\tlret"
        : : "a"(DATA_SEL), "b"(STACK_TOP), "c"(CODE_SEL), "d"(BASE + ENTRY_OFF));
    __builtin_unreachable();
}
