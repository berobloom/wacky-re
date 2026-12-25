/* lan.h: what lan.c (the connections) and lan_race.c (the race for 2 to 8) share. */
#ifndef LAN_H
#define LAN_H
#include <stdbool.h>
#include <stdint.h>

#define LAN_NAME 16

/* A connection that carries messages: a byte with the length, then so many bytes. The first is the kind. */
struct peer {
    int s;                              /* the socket, -1 none */
    bool closed;                        /* the other side is gone, or did something wrong */
    char name[LAN_NAME + 1];
    int in_count, out_count;
    uint8_t in[4096], out[32768];
};

void peer_send(struct peer *p, const void *message, int size);
int peer_receive(struct peer *p, uint8_t message[255]);         /* its size, or 0: nothing there */
void peer_flush(struct peer *p);
void peer_close(struct peer *p);

const char *lan_name(void);                             /* the player's */
void lan_notice(char *text);                            /* a box for two seconds, or until Esc */
bool lan_open_host(void);                               /* says itself what is wrong */
bool lan_accept(struct peer *p);                        /* answers who searches; is there a new player */
void lan_close_host(void);

/* The whole of it: the lobby, the races and the results. joined: NULL for the host. */
void lan_race(struct peer *joined);
#endif
