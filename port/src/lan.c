/* lan.c: the network in place of the modem and the serial cable. The game's link (net_key in src/game) sends
 * packets of six bytes and waits for the answer; here a TCP connection carries the bytes.
 *
 * The host listens on TCP and UDP port 19940. A player who joins asks for games with a UDP broadcast, and the
 * hosts answer with their name. Only addresses of the local network are answered or accepted.
 *
 * All of this runs on the game's thread. */
#ifdef _WIN32
#define _WIN32_WINNT 0x0a00
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
#include <stdio.h>
#include <string.h>

#include "lan.h"
#include "port.h"

/* ---- sockets on Windows and Linux: almost the same */

#ifdef _WIN32
#define poll WSAPoll
#define close closesocket
#define MSG_NOSIGNAL 0
#ifndef TCP_MAXRT
#define TCP_MAXRT 5
#endif

static bool must_wait(void) { return WSAGetLastError() == WSAEWOULDBLOCK || WSAGetLastError() == WSAEINTR; }
static bool port_taken(void) { return WSAGetLastError() == WSAEADDRINUSE || WSAGetLastError() == WSAEACCES; }
#else
static bool must_wait(void) { return errno == EAGAIN || errno == EINTR || errno == EINPROGRESS; }
static bool port_taken(void) { return errno == EADDRINUSE; }
#endif

static void dont_block(int s)
{
#ifdef _WIN32
    u_long on = 1;

    ioctlsocket((SOCKET)s, FIONBIO, &on);
#else
    fcntl(s, F_SETFL, fcntl(s, F_GETFL) | O_NONBLOCK);
#endif
}

static void set(int s, int level, int option, int value)
{
    setsockopt(s, level, option, (const char *)&value, sizeof value);
}

static int new_socket(int type)
{
    int s = (int)socket(AF_INET, type, 0);

    if (s >= 0)
        dont_block(s);
    return s;
}

struct network { uint32_t address, mask; };     /* as in the packets: the first byte first */

static int networks(struct network *list, int most)     /* the ones this computer is on */
{
    int n = 0;
#ifdef _WIN32
    INTERFACE_INFO all[32];
    DWORD size = 0;
    int s = new_socket(SOCK_DGRAM);

    if (s < 0 || WSAIoctl((SOCKET)s, SIO_GET_INTERFACE_LIST, NULL, 0, all, sizeof all, &size, NULL, NULL))
        size = 0;
    if (s >= 0)
        close(s);
    for (DWORD i = 0; i < size / sizeof *all && n < most; i++)
        if ((all[i].iiFlags & (IFF_UP | IFF_LOOPBACK | IFF_POINTTOPOINT)) == IFF_UP) {
            list[n].address = all[i].iiAddress.AddressIn.sin_addr.s_addr;
            list[n++].mask = all[i].iiNetmask.AddressIn.sin_addr.s_addr;
        }
#else
    struct ifaddrs *all, *i;

    if (getifaddrs(&all))
        return 0;
    for (i = all; i && n < most; i = i->ifa_next)
        if (i->ifa_addr && i->ifa_netmask && i->ifa_addr->sa_family == AF_INET
            && (i->ifa_flags & (IFF_RUNNING | IFF_LOOPBACK | IFF_POINTOPOINT)) == IFF_RUNNING) {
            list[n].address = ((struct sockaddr_in *)i->ifa_addr)->sin_addr.s_addr;
            list[n++].mask = ((struct sockaddr_in *)i->ifa_netmask)->sin_addr.s_addr;
        }
    freeifaddrs(all);
#endif
    return n;
}

#define GAMES 6
#define NAME LAN_NAME
#define KIND_COMMBAT 1                  /* the 1994 link game, for two */
#define KIND_RACE 2                     /* a race for 2 to 8 (lan_race.c) */

/* the game's */
extern volatile uint8_t last_scan;       /* the last scancode: 1 is Esc, pressed */
extern char menu_rows[][0x3c];              /* a menu's lines, from 1 */
extern short menu_kind, menu_choice;            /* the kind of menu, and the line it starts on */
extern int esc_pressed;                      /* Esc in a menu */
extern int net_bad, net_bad_max;              /* the errors of an exchange, and how many end the link */
short menu(short lines, short fade, short mode, short banner);
void msgbox(char *text, int y);
void screen_keep(void);                    /* keep the screen, for a box on it */
void screen_back(void);                    /* and put it back */

struct message {                        /* a query, its answer, and the first thing on a connection */
    char magic[6];                      /* "WWLAN1": the last is the version */
    uint8_t what, kind;                 /* '?', '!' or 'H'; KIND_* */
    uint32_t id;                        /* of the host: it may answer from more than one address */
    char name[NAME];
};

struct game {
    uint32_t id;
    struct sockaddr_in address;
    char name[NAME + 1];
    uint8_t kind;                       /* 0: not known yet, an address of --join */
};

static struct { char name[NAME + 1]; const char *address; int port; } options = { .port = 19940 };
static int link_ = -1;                  /* the connection */
static struct { uint8_t bytes[512]; int count, next; } in, out;
static bool closed;
static int host_tcp = -1, host_udp = -1;

/* ---- names and addresses */

static void clean_name(char *to, const char *from, size_t size)         /* what the game's letters can show */
{
    size_t n = 0;

    for (; n < size && from[n]; n++) {
        char c = (char)SDL_toupper((unsigned char)from[n]);

        to[n] = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' ? c : ' ';
    }
    to[n] = 0;
}

void lan_options(const char *name, const char *address)
{
    char host[256] = "";
#ifdef _WIN32
    WSADATA data;

    WSAStartup(MAKEWORD(2, 2), &data);
#endif

    if (!name) {
        gethostname(host, sizeof host - 1);
        host[strcspn(host, ".")] = 0;
        name = host;
    }
    clean_name(options.name, name, NAME);
    if (!options.name[strspn(options.name, " ")])
        strcpy(options.name, "WACKY WHEELS");
    options.address = address;
    if (SDL_getenv("PORT_LAN"))         /* for tests that run side by side */
        options.port = SDL_atoi(SDL_getenv("PORT_LAN"));
}

static bool is_local(struct in_addr address)
{
    uint32_t a = ntohl(address.s_addr);
    struct network list[32];
    bool found = a >> 24 == 127 || a >> 24 == 10 || a >> 20 == 0xac1 || a >> 16 == 0xc0a8 || a >> 16 == 0xa9fe;

    for (int i = found ? 0 : networks(list, SDL_arraysize(list)); i > 0 && !found; i--)
        found = !((list[i - 1].address ^ address.s_addr) & list[i - 1].mask);
    return found;
}

static struct sockaddr_in at(uint32_t address)
{
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons((uint16_t)options.port), .sin_addr.s_addr = address };

    return a;
}

static void own_address(char *to, size_t size)          /* the one that others on the network see */
{
    int s = (int)socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in a = at(inet_addr("192.0.2.1"));  /* nothing is sent: it only picks the interface */
    socklen_t n = sizeof a;

    if (s < 0 || connect(s, (struct sockaddr *)&a, sizeof a) || getsockname(s, (struct sockaddr *)&a, &n))
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (s >= 0)
        close(s);
    inet_ntop(AF_INET, &a.sin_addr, to, (socklen_t)size);
}

static struct message message(uint8_t what, int kind)
{
    static uint32_t id;
    struct message m = { .magic = "WWLAN1", .what = what, .kind = (uint8_t)kind };

    if (!id)
        id = SDL_rand_bits() | 1;
    m.id = id;
    memcpy(m.name, options.name, strnlen(options.name, NAME));
    return m;
}

static bool is_message(const struct message *m, ssize_t size, uint8_t what)
{
    return size == sizeof *m && !memcmp(m->magic, "WWLAN1", 6) && m->what == what
        && (m->kind == KIND_COMMBAT || m->kind == KIND_RACE);
}

/* ---- the connection */

static bool ready(int s, short events, int ms)
{
    struct pollfd p = { s, events, 0 };

    return poll(&p, 1, ms) > 0;
}

static bool escape(void)
{
    if (last_scan != 1)
        return false;
    while (last_scan == 1)
        SDL_Delay(5);
    return true;
}

static void flush(void)
{
    while (out.next < out.count && !closed) {
        ssize_t n = send(link_, (char *)out.bytes + out.next, (size_t)(out.count - out.next), MSG_NOSIGNAL);

        if (n > 0)
            out.next += (int)n;
        else if (n < 0 && must_wait() && ready(link_, POLLOUT, 5000))
            continue;
        else
            closed = true;
    }
    out.next = out.count = 0;
}

void lan_putc(char c)
{
    if (link_ < 0 || closed)
        return;
    out.bytes[out.count++] = (uint8_t)c;
    if (out.count == sizeof out.bytes)
        flush();
}

/* The next byte, or -1. The game asks again and again, so an empty line waits a moment here. */
int lan_getc(void)
{
    if (link_ < 0)
        return -1;
    flush();                            /* a packet goes out whole, when the game wants the answer */
    if (in.next == in.count && !closed) {
        ssize_t n;

        in.next = in.count = 0;
        ready(link_, POLLIN, 1);
        n = recv(link_, (char *)in.bytes, sizeof in.bytes, 0);
        if (n > 0)
            in.count = (int)n;
        else if (n == 0 || !must_wait())
            closed = true;
    }
    if (in.next < in.count)
        return in.bytes[in.next++];
    if (closed)
        net_bad = net_bad_max;                /* one more error ends the link: no use in trying 80 times */
    return -1;
}

int lan_lost(void) { return link_ < 0 || (closed && in.next == in.count); }

void lan_close(void)
{
    if (link_ >= 0) {
        flush();
        close(link_);
        fprintf(stderr, "Link closed%s\n", closed ? ": the other player is gone" : "");
    }
    link_ = -1;
}

/* Both sides say who they are; anything else that connects is not the game. kind: the host's; a player who joins
 * says 0 and gets to know it. The result is the kind, 0 is no. */
static int greet(int s, int kind, char name[NAME + 1])
{
    struct message ours = message('H', kind ? kind : KIND_COMMBAT), theirs;
    size_t got = 0;
    uint64_t stop = SDL_GetTicks() + 2000;

    dont_block(s);
    set(s, IPPROTO_TCP, TCP_NODELAY, 1);
#ifdef _WIN32
    set(s, IPPROTO_TCP, TCP_MAXRT, 15);
#else
    set(s, IPPROTO_TCP, TCP_USER_TIMEOUT, 15000);
#endif
    if (send(s, (char *)&ours, sizeof ours, MSG_NOSIGNAL) != sizeof ours)
        return false;
    while (got < sizeof theirs && SDL_GetTicks() < stop) {
        ssize_t n;

        if (!ready(s, POLLIN, 50))
            continue;
        n = recv(s, (char *)&theirs + got, sizeof theirs - got, 0);
        if (n == 0 || (n < 0 && !must_wait()))
            return false;
        if (n > 0)
            got += (size_t)n;
    }
    if (!is_message(&theirs, (ssize_t)got, 'H'))
        return 0;
    memset(name, 0, NAME + 1);
    memcpy(name, theirs.name, NAME);
    clean_name(name, name, NAME);
    fprintf(stderr, "Link with %s\n", name);
    return kind ? kind : theirs.kind;
}

static void link_start(int s)           /* the bytes of the 1994 link go over this one */
{
    link_ = s;
    closed = false;
    in.count = in.next = out.count = out.next = 0;
}

/* ---- connections with messages, for lan_race.c */

const char *lan_name(void) { return options.name; }

static void peer_start(struct peer *p, int s, const char *name)
{
    p->s = s;
    p->closed = false;
    p->in_count = p->out_count = 0;
    SDL_strlcpy(p->name, name, sizeof p->name);
}

void peer_flush(struct peer *p)
{
    while (p->s >= 0 && !p->closed && p->out_count) {
        ssize_t n = send(p->s, (char *)p->out, (size_t)p->out_count, MSG_NOSIGNAL);

        if (n > 0) {
            p->out_count -= (int)n;
            memmove(p->out, p->out + n, (size_t)p->out_count);
        } else if (n < 0 && must_wait())
            break;                      /* the rest goes with the next */
        else
            p->closed = true;
    }
}

void peer_send(struct peer *p, const void *message, int size)
{
    if (p->s < 0 || p->closed)
        return;
    if (p->out_count + size + 1 > (int)sizeof p->out) {         /* it takes nothing any more */
        p->closed = true;
        return;
    }
    p->out[p->out_count++] = (uint8_t)size;
    memcpy(p->out + p->out_count, message, (size_t)size);
    p->out_count += size;
}

int peer_receive(struct peer *p, uint8_t message[255])
{
    int size;

    if (p->s < 0)
        return 0;
    if (!p->closed && p->in_count < (int)sizeof p->in) {
        ssize_t n = recv(p->s, (char *)p->in + p->in_count, sizeof p->in - (size_t)p->in_count, 0);

        if (n > 0)
            p->in_count += (int)n;
        else if (n == 0 || !must_wait())
            p->closed = true;
    }
    if (!p->in_count || p->in_count < p->in[0] + 1)
        return 0;
    size = p->in[0];
    if (!size) {                        /* there is no empty message */
        p->closed = true;
        p->in_count = 0;
        return 0;
    }
    memcpy(message, p->in + 1, (size_t)size);
    p->in_count -= size + 1;
    memmove(p->in, p->in + size + 1, (size_t)p->in_count);
    return size;
}

void peer_close(struct peer *p)
{
    if (p->s >= 0) {
        peer_flush(p);
        close(p->s);
        fprintf(stderr, "Link with %s closed\n", p->name);
    }
    p->s = -1;
}

/* ---- what the player sees */

void lan_notice(char *text)
{
    screen_keep();
    msgbox(text, 0);
    for (uint64_t stop = SDL_GetTicks() + 2200; SDL_GetTicks() < stop && !escape();)
        SDL_Delay(10);
    screen_back();
}

bool lan_open_host(void)
{
    struct sockaddr_in a = at(htonl(INADDR_ANY));

    host_tcp = new_socket(SOCK_STREAM);
    host_udp = new_socket(SOCK_DGRAM);
#ifdef _WIN32                           /* SO_REUSEADDR would let two hosts have the port there */
    set(host_tcp, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, 1);
    set(host_udp, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, 1);
#else
    set(host_tcp, SOL_SOCKET, SO_REUSEADDR, 1);
#endif
    if (host_tcp < 0 || host_udp < 0 || bind(host_tcp, (struct sockaddr *)&a, sizeof a) || listen(host_tcp, 8)
        || bind(host_udp, (struct sockaddr *)&a, sizeof a)) {
        bool taken = port_taken();

        fprintf(stderr, "Can't host a game on port %d\n", options.port);
        lan_close_host();
        lan_notice(taken ? "ALREADY HOSTING HERE" : "NO NETWORK");
        return false;
    }
    return true;
}

void lan_close_host(void)
{
    if (host_tcp >= 0)
        close(host_tcp);
    if (host_udp >= 0)
        close(host_udp);
    host_tcp = host_udp = -1;
}

/* Answers who searches, and takes a player who connects. Waits for either, but not longer than ms. */
static int host_step(int kind, int ms, char name[NAME + 1])
{
    struct pollfd p[2] = { { host_tcp, POLLIN, 0 }, { host_udp, POLLIN, 0 } };
    struct sockaddr_in a;
    struct message m;
    socklen_t n = sizeof a;
    int s;

    if (poll(p, 2, ms) <= 0)
        return -1;
    if (p[1].revents && is_message(&m, recvfrom(host_udp, (char *)&m, sizeof m, 0, (struct sockaddr *)&a, &n), '?')
        && is_local(a.sin_addr)) {
        m = message('!', kind);
        sendto(host_udp, (char *)&m, sizeof m, 0, (struct sockaddr *)&a, n);
    }
    n = sizeof a;
    if (!p[0].revents || (s = (int)accept(host_tcp, (struct sockaddr *)&a, &n)) < 0)
        return -1;
    if (is_local(a.sin_addr) && greet(s, kind, name))
        return s;
    close(s);
    return -1;
}

bool lan_accept(struct peer *p)
{
    char name[NAME + 1];
    int s = host_step(KIND_RACE, 0, name);

    if (s >= 0)
        peer_start(p, s, name);
    return s >= 0;
}

static bool host(void)
{
    char address[INET_ADDRSTRLEN], text[40], name[NAME + 1];
    int s = -1;

    if (!lan_open_host())
        return false;
    own_address(address, sizeof address);
    SDL_snprintf(text, sizeof text, "%s  %s", options.name, address);
    screen_keep();
    msgbox("WAITING FOR PLAYER TWO", 0);
    msgbox(text, 0x6c);
    msgbox("PRESS ESC TO STOP", 0x7c);
    while (s < 0 && !escape())
        s = host_step(KIND_COMMBAT, 20, name);
    screen_back();
    lan_close_host();
    if (s >= 0)
        link_start(s);
    return s >= 0;
}

static void ask(int udp)                /* every network this computer is on, and this computer */
{
    struct message m = message('?', KIND_COMMBAT);
    struct sockaddr_in a = at(htonl(INADDR_LOOPBACK));
    struct network list[32];
    int n = networks(list, SDL_arraysize(list));

    sendto(udp, (char *)&m, sizeof m, 0, (struct sockaddr *)&a, sizeof a);
    for (int i = 0; i < n; i++) {
        a = at(list[i].address | ~list[i].mask);
        sendto(udp, (char *)&m, sizeof m, 0, (struct sockaddr *)&a, sizeof a);
    }
}

/* Looks for a second, and on until there is a game. -1: Esc. */
static int search(struct game *games, int count)
{
    int udp = new_socket(SOCK_DGRAM), start = count;
    uint64_t begin = SDL_GetTicks(), next = 0;
    bool stopped = false;

    set(udp, SOL_SOCKET, SO_BROADCAST, 1);
    screen_keep();
    msgbox("SEARCHING FOR GAMES", 0);
    while (!(stopped = escape()) && (SDL_GetTicks() < begin + 1000 || !count)) {
        struct message m;
        struct sockaddr_in a;
        socklen_t n = sizeof a;
        int i;

        if (SDL_GetTicks() >= next) {
            ask(udp);
            next = SDL_GetTicks() + 400;
        }
        if (!ready(udp, POLLIN, 20) || !is_message(&m, recvfrom(udp, (char *)&m, sizeof m, 0, (struct sockaddr *)&a, &n), '!')
            || !is_local(a.sin_addr))
            continue;
        for (i = start; i < count && games[i].id != m.id; i++)
            ;
        if (i == count && count < GAMES) {
            char name[NAME + 1] = "";

            memcpy(name, m.name, NAME);
            games[count].id = m.id;
            games[count].address = a;
            games[count].kind = m.kind;
            clean_name(games[count++].name, name, NAME);
        }
    }
    screen_back();
    if (udp >= 0)
        close(udp);
    return stopped ? -1 : count;
}

static int join_game(const struct game *g)       /* the kind of game, 0: no connection */
{
    static struct peer peer;
    char name[NAME + 1];
    int s = new_socket(SOCK_STREAM), error = 0;
    socklen_t n = sizeof error;
    int kind = 0;

    screen_keep();
    msgbox("CONNECTING", 0);
    if (s >= 0 && (!connect(s, (const struct sockaddr *)&g->address, sizeof g->address) || must_wait())) {
        uint64_t stop = SDL_GetTicks() + 4000;

        while (SDL_GetTicks() < stop && !escape())
            if (ready(s, POLLOUT, 20)) {
                if (!getsockopt(s, SOL_SOCKET, SO_ERROR, (char *)&error, &n) && !error)
                    kind = greet(s, 0, name);
                break;
            }
    }
    screen_back();
    if (!kind) {
        if (s >= 0)
            close(s);
        lan_notice("COULD NOT CONNECT");
    } else if (kind == KIND_COMMBAT)
        link_start(s);
    else {
        peer_start(&peer, s, name);
        lan_race(&peer);
    }
    return kind;
}

static bool join(void)
{
    for (;;) {
        struct game games[GAMES] = { 0 };
        int count = 0, chosen, kind;

        if (options.address) {          /* --join: always on the list, found or not */
            games[0].address = at(0);
            if (inet_pton(AF_INET, options.address, &games[0].address.sin_addr) != 1) {
                lan_notice("BAD ADDRESS AFTER ##JOIN");
                return false;
            }
            SDL_strlcpy(games[count++].name, options.address, sizeof games[0].name);
        }
        if ((count = search(games, count)) < 0)
            return false;
        for (int i = 0; i < count; i++)
            SDL_snprintf(menu_rows[i + 1], 0x3c, " %-16s %-8s ", games[i].name,
                         games[i].kind == KIND_RACE ? "RACE" : games[i].kind ? "COMM#BAT" : "");
        SDL_snprintf(menu_rows[count + 1], 0x3c, " %-25s ", "SEARCH AGAIN");
        SDL_snprintf(menu_rows[count + 2], 0x3c, " %-25s ", "LEAVE THIS MENU");
        menu_kind = 0xd;
        menu_choice = 1;
        chosen = menu((short)(count + 2), 0, 0, 0);
        if (esc_pressed || chosen == count + 2)
            return false;
        if (chosen <= count && (kind = join_game(&games[chosen - 1])))
            return kind == KIND_COMMBAT;
    }
}

/* In place of the baud rate and the modem (CMakeLists.txt): 1 when there is a player at the other end of the 1994 link.
 * The race for 2 to 8 is played here, before the 0. */
int lan_connect(int hosting)
{
    short chosen;

    lan_close();
    if (!hosting)
        return join();
    strcpy(menu_rows[1], " COMM#BAT~ FOR TWO  ");
    strcpy(menu_rows[2], " RACE FOR 2 TO 8    ");
    strcpy(menu_rows[3], " LEAVE THIS MENU    ");
    menu_kind = 0xd;
    menu_choice = 1;
    chosen = menu(3, 0, 0, 0);
    if (esc_pressed || chosen == 3)
        return false;
    if (chosen == 1)
        return host();
    if (lan_open_host()) {
        lan_race(NULL);
        lan_close_host();
    }
    return false;
}
