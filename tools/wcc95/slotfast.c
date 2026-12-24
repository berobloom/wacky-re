/* slotfast.c: the search loop of slotsearch.py --fast (same simulation, some 50 times quicker).
   stdin (written by slotsearch.py): NV NN NR SECONDS SEED MAXHITS; ids[NV]; entry node of each variable and its place in the
   first list (NV pairs, in list order); steps of each variable (count, values); NM and the NM places whose variables may be exchanged; var of each node (-1 none); rank of each node
   in the wanted frame (-1 not in it); then NR rounds: kind (0 rough, 1 slot), fresh list, and for every node
   present (2: not the variable itself: a split-off piece, or its node used again) flag id sav(-1 none) size off; the first round's fresh list is the whole list. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define MN 2000
#define MR 40
#define MV 80
typedef struct { int has, f, id, sz, off; long sav; } T;
static long CYC = 100000;            /* tries in one annealing; the environment's SLOTCYC sets it, for short runs from a good order */
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static T at[MR][MN]; static int fresh[MR][MN], nf[MR], kind[MR], var[MN], want[MN], ids[MV], ent[MV], pos[MV], st[MV][8], ns[MV];
static int NV, NN, NR, NM, mv[MV]; static T w[MN]; static unsigned long long rs;
static unsigned rnd(unsigned n) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)((rs >> 11) % n); }
static int rough(const T *a, const T *b)
{
    if (a->f & 1 && !(b->f & 1)) return 0;
    if (!(a->f & 1) && b->f & 1) return 1;
    if (a->sav < 0) return b->sav >= 0 ? 0 : a->id > b->id;
    if (b->sav < 0) return 1;
    return a->sav > b->sav;
}
static int slot(const T *a, const T *b)
{
    int fa = a->f & 2, fb = b->f & 2;
    if (fa && !fb) return 1;
    if (fb && !fa) return 0;
    if (a->sz != b->sz) return a->sz < b->sz;
    return a->id == b->id && a->off > b->off;
}
static void sort(int *a, int n, int k)
{
    int gap = n, adj = 1, i, sw, t;
    if (n < 2) return;
    for (;;) {
        adj = !adj; gap = gap / 2 + adj;
        do {
            sw = 0;
            for (i = 0; i + gap < n; i++)
                if (k ? slot(&w[a[i + gap]], &w[a[i]]) : rough(&w[a[i + gap]], &w[a[i]])) { t = a[i]; a[i] = a[i + gap]; a[i + gap] = t; sw = 1; }
        } while (sw);
        if (gap == 1) return;
    }
}
static int out[MN], no;
/* o[k]: which variable stands k-th; add[v]: its extra weight */
static int frame(const int *o, const long *add)
{
    static int cur[MN], nx[MN]; int n = nf[0], r, i, k, s = 0, idm[MV];
    for (k = 0; k < NV; k++) idm[o[k]] = ids[k];
    memcpy(cur, fresh[0], n * sizeof *cur);
    for (k = 0; k < NV; k++) cur[pos[k]] = ent[o[k]];
    for (r = 0; r < NR; r++) {
        if (r) {
            int m = nf[r]; memcpy(nx, fresh[r], m * sizeof *nx);
            for (i = 0; i < n; i++) if (at[r][cur[i]].has) nx[m++] = cur[i];
            memcpy(cur, nx, m * sizeof *cur); n = m;
        }
        for (i = 0; i < n; i++) {
            int q = cur[i]; w[q] = at[r][q];
            if (!kind[r] && var[q] >= 0 && w[q].has == 1) { w[q].id = idm[var[q]]; if (w[q].sav >= 0) w[q].sav += add[var[q]]; }
        }
        sort(cur, n, kind[r]);
    }
    no = 0;
    for (i = 0; i < n; i++) if (want[cur[i]] >= 0) out[no++] = want[cur[i]];
    for (i = 0; i < no; i++) for (k = 0; k < i; k++) s += out[k] < out[i];
    return s;
}
static void show(const char *what, int s, const int *o, const long *add)
{
    int i; printf("%s %d", what, s);
    for (i = 0; i < NV; i++) printf(" %d", o[i]);
    for (i = 0; i < NV; i++) if (add[i]) printf(" %d=%ld", i, add[i]);
    printf("\n"); fflush(stdout);
}
int main(void)
{
    double sec, heat; int seed, mh, i, j, r, k, top = 0, best = -1, curs = -1, hits = 0, stale = 0, any = 0; long tries = 0;
    int o[MV], c[MV]; long a[MV] = {0}, d[MV]; double t0;
    if (getenv("SLOTCYC")) CYC = atol(getenv("SLOTCYC"));
    if (scanf("%d %d %d %lf %d %d %lf", &NV, &NN, &NR, &sec, &seed, &mh, &heat) != 7 || NV > MV || NN > MN || NR > MR) return 2;
    for (i = 0; i < NV; i++) scanf("%d", ids + i);
    for (i = 0; i < NV; i++) scanf("%d %d", ent + i, pos + i);
    for (i = 0; i < NV; i++) { scanf("%d", ns + i); any += ns[i]; for (j = 0; j < ns[i]; j++) scanf("%d", &st[i][j]); }
    scanf("%d", &NM); for (i = 0; i < NM; i++) scanf("%d", mv + i);
    for (i = 0; i < NN; i++) scanf("%d", var + i);
    for (i = 0; i < NN; i++) { scanf("%d", want + i); top += want[i] >= 0; }
    for (r = 0; r < NR; r++) {
        scanf("%d %d", kind + r, nf + r); for (i = 0; i < nf[r]; i++) scanf("%d", &fresh[r][i]);
        for (i = 0; i < NN; i++) { T *t = &at[r][i]; scanf("%d %d %d %ld %d %d", &t->has, &t->f, &t->id, &t->sav, &t->sz, &t->off); }
    }
    top = top * (top - 1) / 2; rs = 88172645463325252ULL ^ ((unsigned long long)seed * 0x9E3779B97F4A7C15ULL); t0 = now();
    for (i = 0; i < NV; i++) o[i] = i;
    k = frame(o, a); printf("START %d", k); for (i = 0; i < no; i++) printf(" %d", out[i]); printf("\n"); fflush(stdout);
    while (hits < mh) {
        if (!(tries & 255) && now() - t0 >= sec) break;
        memcpy(c, o, sizeof c); memcpy(d, a, sizeof d);
        for (j = 1 + rnd(3) * (int)rnd(2); j > 0; j--) {
            if (!any || rnd(10) < 6) { int x = mv[rnd(NM)], y = mv[rnd(NM)], t = c[x]; c[x] = c[y]; c[y] = t; }
            else { int v; do v = rnd(NV); while (!ns[v]); d[v] = rnd(2) ? 0 : (long)(1 + rnd(4)) * st[v][rnd(ns[v])]; }
        }
        k = frame(c, d); tries++; stale++;
        if (heat > 0) {                 /* annealing: the temperature falls from heat to a twentieth of it, then starts again */
            double T = heat * pow(.05, (double)(tries % CYC) / CYC); stale = 0;
            if (k < curs && rnd(1000000) < 1e6 * exp((k - curs) / T)) { curs = k; memcpy(o, c, sizeof c); memcpy(a, d, sizeof d); }
        }
        if (k >= curs) { if (k > curs) stale = 0; curs = k; memcpy(o, c, sizeof c); memcpy(a, d, sizeof d); }
        if (k > best) { best = k; show("BEST", k, c, d); }
        if (k == top) { hits++; show("HIT", k, c, d); }
        if (k == top || stale > 20000) {
            for (i = NM - 1; i > 0; i--) { int x = mv[rnd(i + 1)], t = o[mv[i]]; o[mv[i]] = o[x]; o[x] = t; }
            memset(a, 0, sizeof a); curs = -1; stale = 0;
        }
    }
    printf("DONE %ld %d %d\n", tries, best, top); return 0;
}
