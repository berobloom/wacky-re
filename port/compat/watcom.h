/* Included ahead of the original's C (CMakeLists.txt): what Watcom's compiler and library have and
 * gcc and glibc don't, and the calls that go to the port instead of the C library. */
#ifndef COMPAT_WATCOM_H
#define COMPAT_WATCOM_H
char *port_itoa(int value, char *buffer, int radix);
char *port_strupr(char *s);
/* names of the port's own: Windows has these two, and SDL calls them there */
#define itoa port_itoa
#define strupr port_strupr

/* The game's data object holds the seed of Watcom's rand, and its races depend on the sequence. */
#define rand wc_rand
#define srand wc_srand
/* DOS file names in any case; what the game writes goes to the save folder (port/src/files.c). */
#define fopen port_fopen
/* The game runs on a thread of its own: its exit has to end the program from the main thread. */
#define exit port_exit
/* It ignores Watcom's numbers for SIGFPE and SIGILL, which mean something else here. */
#define signal port_signal
#define cdecl

/* The game reads through a few NULL pointers. DOS/4GW lets it: it gets the interrupt table at linear 0.
 * Here it gets a copy (port/src/data.c). */
extern unsigned int null_page[];
#define OR_NULL_PAGE(p) ((p) ? (p) : (void *)null_page)

/* The link game's bytes go over the network (port/src/lan.c), and not to a serial port. */
int lan_connect(int hosting);
int lan_getc(void);
void lan_putc(char c);
int lan_lost(void);
void lan_close(void);

/* The race for 2 to 8 (port/src/lan_race.c). Without one, lan_racing is 0 and these do nothing. */
extern int lan_racing, lan_drivers;
void lan_grid(void);
void lan_begin(void);
int lan_frame(void);
void lan_keys(void);
void lan_overlay(void);
int lan_remote(int i);
int lan_human(int i);
int lan_not_ours(int i);
int lan_finish(int i);
int lan_placed(void);
void lan_shot(void);
void lan_hit(int i);
#endif
