/* Network link between cabinets over TCP (user's choice 2026-12-03: no emulation of the real link board; see
 * netlink.c and docs/notes.md "Network link"). */
#ifndef NETLINK_H
#define NETLINK_H
#include <stdint.h>

#define NL_BLOCK 0x700          /* one cabinet's block: the game writes [0x14] = frame size 0x0E00 >> 1 */
#define NL_DATA (2 * NL_BLOCK)  /* what a node receives at 0x2000 + [0x14]: its upstream's block, then the one before */
#define NL_PORT 7300            /* default TCP port of the host */
#define NL_ANY 0xffffffffu

typedef struct { int up, down, reconnected; int id, count, relup; uint32_t gen; } NlEvents;

int  nl_host(int port);                         /* start the hub in this process (listening on port) */
void nl_client(const char *host, int port);     /* connect this cabinet to a hub (retries until it is there) */
int  nl_connected(void);
void nl_ready(int mode);                        /* the game wrote its mode byte: 0 relay, 1 master, >= 2 slave */
void nl_reset(void);                            /* the game left the network (link board disabled or re-enabled) */
void nl_block(uint32_t gen, uint32_t e, const uint8_t *block);
void nl_poll(NlEvents *ev);                     /* events since the last poll (cleared) */
int  nl_wait_up(int ms);                        /* wait until an UP (or DOWN) event is pending */
/* Take received data number e (NL_ANY: the oldest queued); wait up to ms. 1 taken, 0 none, -1 link lost. */
int  nl_take(uint32_t e, uint8_t *out, int ms);
/* VR colour choices (src/board/vrcol.c): send this cabinet's (side, 8 choices); get the last received for a side */
void nl_colour_send(int side, const uint8_t choices[8]);
int  nl_colour_get(int side, uint8_t out[8]);
/* PORT CHANGE (relay follows the first-started game): the exchange at which the game on each relay slot started
 * (slot 0 = last slave, slot 1 = master, as in the relay's data). NL_START_NONE: that board is in attract (status
 * 0x10); NL_START_UNKNOWN: no 0x10 seen yet in this network generation. 1 if the hub has sent it. */
#define NL_START_NONE    0xffffffffu
#define NL_START_UNKNOWN 0xfffffffeu
int  nl_relay_order(uint32_t out[2]);

#endif
