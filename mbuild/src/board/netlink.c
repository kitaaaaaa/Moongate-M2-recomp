/* Network link between cabinets over TCP: a modern replacement for the Model 2 link board ring (user's choice,
 * 2026-12-03: "skip emulating the real network hardware entirely"). One process hosts a hub; every cabinet, the host's
 * own included, connects to it as a client.
 *
 * What the games see is kept as the link board firmware EPR-18643A leaves it (docs/sections/link_board.md, read
 * statically): shared[0] = 1 when the network is up, [2] node id, [3] node count (relays not counted), [4] relays
 * upstream; each frame every node's 0x700-byte block at 0x2000 travels to the next node downstream, which receives
 * 0xE00 bytes at 0x2000 + [0x14]: its upstream neighbour's block, then the block that neighbour had received.
 *
 * Ring order: the master (mode 1), then the slaves (mode >= 2) in the order they became ready. Master id 1, slaves
 * S+1 .. 2 downstream, count S+1, as the firmware numbers them. Relays (mode 0) watch: each gets the view of a relay
 * sitting between the last slave and the master (id 1, data = last slave's block, then the master's), and its own
 * block is not passed on, so relays never change what the players receive. (On the real ring a relay's own block
 * would be passed on; vonu reads only its upstream neighbour's block, see link_board.md gap G8. Not copied here.)
 *
 * Players run in lockstep: a player's frame e waits for the data of frame e - delay. Relays never hold anyone up.
 *
 * Messages: u8 type, u32 length (little-endian), payload. */
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "netlink.h"

enum { M_HELLO = 1, M_READY, M_RESET, M_BLOCK, M_UP, M_DATA, M_DOWN, M_COLOUR, M_ORDER };   /* M_COLOUR: src/board/vrcol.c (side, 8 choices), passed on to every other cabinet */
/* M_ORDER (PORT CHANGE, hub -> relays only): u32 start exchange of the game on relay slot 0, then slot 1 (NL_START_*
 * in netlink.h). Clients that do not know it ignore it (the client loop skips unknown types). */
#define NL_VERSION 1

static int send_all(SOCKET s, const void *p, int n)
{
    const char *c = p;
    while (n > 0) { int k = send(s, c, n, 0); if (k <= 0) return -1; c += k; n -= k; }
    return 0;
}
static int recv_all(SOCKET s, void *p, int n)
{
    char *c = p;
    while (n > 0) { int k = recv(s, c, n, 0); if (k <= 0) return -1; c += k; n -= k; }
    return 0;
}
static int send_msg(SOCKET s, CRITICAL_SECTION *lk, int type, const void *a, int na, const void *b, int nb)
{
    uint8_t h[5] = { (uint8_t)type, (uint8_t)(na + nb), (uint8_t)((na + nb) >> 8), (uint8_t)((na + nb) >> 16), 0 };
    EnterCriticalSection(lk);
    int r = send_all(s, h, 5);
    if (!r && na) r = send_all(s, a, na);
    if (!r && nb) r = send_all(s, b, nb);
    LeaveCriticalSection(lk);
    return r;
}
static int recv_msg(SOCKET s, int *type, uint8_t *buf, int cap)
{
    uint8_t h[5];
    if (recv_all(s, h, 5)) return -1;
    int n = h[1] | h[2] << 8 | h[3] << 16 | h[4] << 24;
    if (n < 0 || n > cap) return -1;
    if (n && recv_all(s, buf, n)) return -1;
    *type = h[0];
    return n;
}
static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }
static uint32_t get32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

static void wsa(void)
{
    static int done;
    if (!done) { WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); done = 1; }
}

/* ---------------- hub ---------------- */
#define HUB_MAX 16
#define HUB_PLAYERS 8
#define HUB_WIN 256
typedef struct { SOCKET s; CRITICAL_SECTION lk; int used, ready, mode, order, ring, up; char name[64]; } HubClient;
static HubClient hub[HUB_MAX];
static CRITICAL_SECTION hub_cs;
static int hub_formed, hub_n, hub_ring[HUB_PLAYERS], hub_order;
static uint32_t hub_gen;
static uint32_t hub_tag[HUB_WIN], hub_have[HUB_WIN];
static uint8_t hub_blk[HUB_WIN][HUB_PLAYERS][NL_BLOCK];
/* PORT CHANGE (relay follows the first-started game, user's choice 2026-12-04): per ring node, the exchange at which
 * its current game started. A board's status is the u16 at +4 of its block (the relay reads slot status at
 * 0x5024E4 + slot*0x700, slots at 0x5024E0; vonr attract scan 0x22A0C). Measured (work/scratch/relayjoin rjA, rfA-rfD
 * _sum.txt): boot shows 0x00 before the first 0x10 (attract); a game start is 0x10 -> 0x00 -> 0x23; game over is
 * 0x13 -> 0x10. So: 0x10 = no game; the first other status after a 0x10 = the game's start. Checked in relayjoin
 * rjC-rjF (hub log of a test build): the +4 words follow the boards' own status 0x5032F4 (0x10, 0x23, 0x00, 0x13). */
static uint32_t hub_start[HUB_PLAYERS];
static uint8_t hub_seen10[HUB_PLAYERS];

static void hub_order_msg(uint8_t p[8])   /* slot 0 = ring n-1 (last slave), slot 1 = ring n-2 (the master when n = 2) */
{
    put32(p, hub_start[hub_n - 1]);
    put32(p + 4, hub_start[(hub_n - 2 + hub_n) % hub_n]);
}

static void hub_up(int c, int id, int count, int relup)
{
    uint8_t p[8] = { (uint8_t)id, (uint8_t)count, (uint8_t)relup, 0 };
    put32(p + 4, hub_gen);
    hub[c].up = 1;
    send_msg(hub[c].s, &hub[c].lk, M_UP, p, 8, NULL, 0);
    if (hub[c].mode == 0) { uint8_t o[8]; hub_order_msg(o); send_msg(hub[c].s, &hub[c].lk, M_ORDER, o, 8, NULL, 0); }   /* PORT CHANGE */
    fprintf(stderr, "link hub: %s up as %s, id %d of %d\n", hub[c].name, hub[c].mode == 0 ? "relay" : hub[c].mode == 1 ? "master" : "slave", id, count);
}

static void hub_try_form(void)   /* hub_cs held */
{
    int relays = 0;
    if (!hub_formed) {
        int master = -1, sl[HUB_PLAYERS], ns = 0;
        for (int c = 0; c < HUB_MAX; c++)
            if (hub[c].used && hub[c].ready && hub[c].mode == 1 && (master < 0 || hub[c].order < hub[master].order)) master = c;
        if (master < 0) return;
        for (int k = 0; k < HUB_MAX && ns < HUB_PLAYERS - 1; k++) {   /* slaves in the order they became ready */
            int best = -1;
            for (int c = 0; c < HUB_MAX; c++) {
                if (!hub[c].used || !hub[c].ready || hub[c].mode < 2) continue;
                int taken = 0;
                for (int j = 0; j < ns; j++) taken |= sl[j] == c;
                if (!taken && (best < 0 || hub[c].order < hub[best].order)) best = c;
            }
            if (best < 0) break;
            sl[ns++] = best;
        }
        if (!ns) return;
        hub_formed = 1; hub_gen++; hub_n = ns + 1;
        memset(hub_have, 0, sizeof hub_have);
        for (int r = 0; r < HUB_PLAYERS; r++) { hub_start[r] = NL_START_UNKNOWN; hub_seen10[r] = 0; }   /* PORT CHANGE */
        hub_ring[0] = master; hub[master].ring = 0;
        for (int j = 0; j < ns; j++) { hub_ring[j + 1] = sl[j]; hub[sl[j]].ring = j + 1; }
        fprintf(stderr, "link hub: network formed, %d nodes (generation %u)\n", hub_n, hub_gen);
        hub_up(master, 1, hub_n, 0);
        for (int j = 0; j < ns; j++) hub_up(sl[j], ns + 1 - j, hub_n, 0);
    }
    for (int c = 0; c < HUB_MAX; c++)
        if (hub[c].used && hub[c].ready && hub[c].mode == 0) { if (!hub[c].up) hub_up(c, 1, hub_n, relays); relays++; }
}

static void hub_break(int leaving)   /* hub_cs held: a player left; everyone else is told the link is down */
{
    if (!hub_formed) return;
    hub_formed = 0;
    fprintf(stderr, "link hub: %s left, network down\n", hub[leaving].name);
    for (int c = 0; c < HUB_MAX; c++) {
        if (!hub[c].used || !hub[c].up) continue;
        hub[c].up = 0; hub[c].ring = -1;
        if (c != leaving) send_msg(hub[c].s, &hub[c].lk, M_DOWN, NULL, 0, NULL, 0);
    }
}

static void hub_leave(int c)   /* hub_cs held */
{
    if (hub[c].up && hub[c].mode != 0) hub_break(c);
    hub[c].ready = 0; hub[c].up = 0; hub[c].ring = -1;
}

static void hub_block(int c, uint32_t gen, uint32_t e, const uint8_t *b)   /* hub_cs held */
{
    if (!hub_formed || gen != hub_gen || !hub[c].up || hub[c].ring < 0) return;
    int w = e % HUB_WIN, n = hub_n;
    if (hub_tag[w] != e || !hub_have[w]) { hub_tag[w] = e; hub_have[w] = 0; }
    memcpy(hub_blk[w][hub[c].ring], b, NL_BLOCK);
    hub_have[w] |= 1u << hub[c].ring;
    if (hub_have[w] != (1u << n) - 1) return;
    uint8_t p[4]; put32(p, e);
    int order_changed = 0;   /* PORT CHANGE: game start per ring node (see hub_start) */
    for (int r = 0; r < n; r++) {
        int st = hub_blk[w][r][4] | hub_blk[w][r][5] << 8;
        if (st == 0x10) { if (hub_start[r] != NL_START_NONE) order_changed = 1; hub_start[r] = NL_START_NONE; hub_seen10[r] = 1; }
        else if (hub_seen10[r] && hub_start[r] == NL_START_NONE) { hub_start[r] = e; order_changed = 1; }
    }
    uint8_t o[8]; hub_order_msg(o);
    for (int i = 0; i < n; i++) {   /* player i: upstream neighbour's block, then the one before it */
        int u = (i + n - 1) % n, uu = (i + n - 2) % n, d = hub_ring[i];
        EnterCriticalSection(&hub[d].lk);
        uint8_t h[5] = { M_DATA, (4 + NL_DATA) & 0xff, (4 + NL_DATA) >> 8, 0, 0 };
        if (!send_all(hub[d].s, h, 5) && !send_all(hub[d].s, p, 4) && !send_all(hub[d].s, hub_blk[w][u], NL_BLOCK)) send_all(hub[d].s, hub_blk[w][uu], NL_BLOCK);
        LeaveCriticalSection(&hub[d].lk);
    }
    for (int d = 0; d < HUB_MAX; d++) {   /* relays: the view between the last slave and the master */
        if (!hub[d].used || !hub[d].up || hub[d].mode != 0) continue;
        if (order_changed) send_msg(hub[d].s, &hub[d].lk, M_ORDER, o, 8, NULL, 0);   /* PORT CHANGE: before this exchange's data */
        EnterCriticalSection(&hub[d].lk);
        uint8_t h[5] = { M_DATA, (4 + NL_DATA) & 0xff, (4 + NL_DATA) >> 8, 0, 0 };
        if (!send_all(hub[d].s, h, 5) && !send_all(hub[d].s, p, 4) && !send_all(hub[d].s, hub_blk[w][n - 1], NL_BLOCK)) send_all(hub[d].s, hub_blk[w][(n - 2 + n) % n], NL_BLOCK);
        LeaveCriticalSection(&hub[d].lk);
    }
    hub_have[w] = 0;
}

static DWORD WINAPI hub_client_thread(LPVOID arg)
{
    int c = (int)(intptr_t)arg, type, n;
    static uint8_t bufs[HUB_MAX][16 + NL_BLOCK];
    uint8_t *buf = bufs[c];
    while ((n = recv_msg(hub[c].s, &type, buf, sizeof bufs[0])) >= 0) {
        EnterCriticalSection(&hub_cs);
        if (type == M_HELLO && n >= 4 && get32(buf) != NL_VERSION) {
            fprintf(stderr, "link hub: %s has protocol %u, this build %u; dropped\n", hub[c].name, get32(buf), NL_VERSION);
            LeaveCriticalSection(&hub_cs);
            break;
        } else if (type == M_READY && n >= 1) {
            if (hub[c].ready) hub_leave(c);
            hub[c].ready = 1; hub[c].mode = buf[0]; hub[c].order = hub_order++;
            fprintf(stderr, "link hub: %s ready as %s\n", hub[c].name, buf[0] == 0 ? "relay" : buf[0] == 1 ? "master" : "slave");
            hub_try_form();
        } else if (type == M_RESET) {
            hub_leave(c);
            hub_try_form();
        } else if (type == M_BLOCK && n == 8 + NL_BLOCK) {
            hub_block(c, get32(buf), get32(buf + 4), buf + 8);
        } else if (type == M_COLOUR && n == 9) {
            for (int d = 0; d < HUB_MAX; d++)
                if (d != c && hub[d].used) send_msg(hub[d].s, &hub[d].lk, M_COLOUR, buf, 9, NULL, 0);
        }
        LeaveCriticalSection(&hub_cs);
    }
    EnterCriticalSection(&hub_cs);
    fprintf(stderr, "link hub: %s disconnected\n", hub[c].name);
    hub_leave(c);
    closesocket(hub[c].s);
    hub[c].used = 0;
    hub_try_form();
    LeaveCriticalSection(&hub_cs);
    return 0;
}

static DWORD WINAPI hub_accept_thread(LPVOID arg)
{
    SOCKET ls = (SOCKET)(uintptr_t)arg;
    for (;;) {
        struct sockaddr_storage sa; int sl = sizeof sa;
        SOCKET s = accept(ls, (struct sockaddr *)&sa, &sl);
        if (s == INVALID_SOCKET) { Sleep(100); continue; }
        int one = 1; setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (char *)&one, sizeof one);
        EnterCriticalSection(&hub_cs);
        int c = 0;
        while (c < HUB_MAX && hub[c].used) c++;
        if (c == HUB_MAX) { LeaveCriticalSection(&hub_cs); closesocket(s); continue; }
        hub[c].s = s; hub[c].used = 1; hub[c].ready = hub[c].up = 0; hub[c].ring = -1;
        char host[48] = "?", serv[16] = "?";
        getnameinfo((struct sockaddr *)&sa, sl, host, sizeof host, serv, sizeof serv, NI_NUMERICHOST | NI_NUMERICSERV);
        snprintf(hub[c].name, sizeof hub[c].name, "%s:%s", host, serv);
        fprintf(stderr, "link hub: %s connected\n", hub[c].name);
        LeaveCriticalSection(&hub_cs);
        CloseHandle(CreateThread(NULL, 0, hub_client_thread, (LPVOID)(intptr_t)c, 0, NULL));
    }
}

int nl_host(int port)
{
    wsa();
    InitializeCriticalSection(&hub_cs);
    for (int c = 0; c < HUB_MAX; c++) InitializeCriticalSection(&hub[c].lk);
    SOCKET ls = socket(AF_INET6, SOCK_STREAM, IPPROTO_TCP);
    int v6 = ls != INVALID_SOCKET;
    if (v6) {   /* dual stack: IPv6 and IPv4 clients */
        int zero = 0; setsockopt(ls, IPPROTO_IPV6, IPV6_V6ONLY, (char *)&zero, sizeof zero);
        struct sockaddr_in6 a = { 0 }; a.sin6_family = AF_INET6; a.sin6_port = htons((u_short)port); a.sin6_addr = in6addr_any;
        if (bind(ls, (struct sockaddr *)&a, sizeof a)) { closesocket(ls); v6 = 0; }
    }
    if (!v6) {
        ls = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        struct sockaddr_in a = { 0 }; a.sin_family = AF_INET; a.sin_port = htons((u_short)port); a.sin_addr.s_addr = INADDR_ANY;
        if (ls == INVALID_SOCKET || bind(ls, (struct sockaddr *)&a, sizeof a)) {
            fprintf(stderr, "link: cannot listen on port %d (error %d)\n", port, WSAGetLastError());
            return -1;
        }
    }
    if (listen(ls, 8)) { fprintf(stderr, "link: listen failed (error %d)\n", WSAGetLastError()); return -1; }
    fprintf(stderr, "link: hosting on port %d\n", port);
    CloseHandle(CreateThread(NULL, 0, hub_accept_thread, (LPVOID)(uintptr_t)ls, 0, NULL));
    return 0;
}

/* ---------------- client (this cabinet) ---------------- */
#define CQ 64
static CRITICAL_SECTION cl_cs, cl_send;
static CONDITION_VARIABLE cl_cv;
static SOCKET cl_s = INVALID_SOCKET;
static int cl_conn;
static NlEvents cl_ev;
static uint32_t cq_e[CQ];
static uint8_t cq_d[CQ][NL_DATA];
static int cq_head, cq_tail;
static uint8_t cl_colour[2][8]; static int cl_colour_have[2], cl_started;
static uint32_t cl_order[2]; static int cl_order_have;   /* PORT CHANGE: M_ORDER from the hub (relays) */
static char cl_host[256];
static int cl_port;

static DWORD WINAPI client_thread(LPVOID arg)
{
    (void)arg;
    static uint8_t buf[16 + NL_DATA];
    int warned = 0;
    for (;;) {
        struct addrinfo hints = { 0 }, *res = NULL;
        char ps[16]; snprintf(ps, sizeof ps, "%d", cl_port);
        hints.ai_family = AF_UNSPEC; hints.ai_socktype = SOCK_STREAM; hints.ai_protocol = IPPROTO_TCP;
        SOCKET s = INVALID_SOCKET;
        if (!getaddrinfo(cl_host, ps, &hints, &res)) {
            for (struct addrinfo *a = res; a && s == INVALID_SOCKET; a = a->ai_next) {
                s = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
                if (s != INVALID_SOCKET && connect(s, a->ai_addr, (int)a->ai_addrlen)) { closesocket(s); s = INVALID_SOCKET; }
            }
            freeaddrinfo(res);
        }
        if (s == INVALID_SOCKET) {
            if (!warned++) fprintf(stderr, "link: waiting for the host %s port %d\n", cl_host, cl_port);
            Sleep(250);
            continue;
        }
        warned = 0;
        int one = 1; setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (char *)&one, sizeof one);
        uint8_t v[4]; put32(v, NL_VERSION);
        EnterCriticalSection(&cl_cs);
        cl_s = s; cl_conn = 1; cl_ev.reconnected = 1;
        LeaveCriticalSection(&cl_cs);
        send_msg(s, &cl_send, M_HELLO, v, 4, NULL, 0);
        fprintf(stderr, "link: connected to %s port %d\n", cl_host, cl_port);
        int type, n;
        while ((n = recv_msg(s, &type, buf, sizeof buf)) >= 0) {
            EnterCriticalSection(&cl_cs);
            if (type == M_UP && n >= 8) {
                cl_ev.up = 1; cl_ev.down = 0; cl_ev.id = buf[0]; cl_ev.count = buf[1]; cl_ev.relup = buf[2]; cl_ev.gen = get32(buf + 4);
                cq_head = cq_tail = 0;
            } else if (type == M_DOWN) {
                cl_ev.down = 1; cl_ev.up = 0; cq_head = cq_tail = 0; cl_order_have = 0;
            } else if (type == M_ORDER && n == 8) {
                cl_order[0] = get32(buf); cl_order[1] = get32(buf + 4); cl_order_have = 1;
            } else if (type == M_COLOUR && n == 9) {
                memcpy(cl_colour[buf[0] & 1], buf + 1, 8); cl_colour_have[buf[0] & 1] = 1;
            } else if (type == M_DATA && n == 4 + NL_DATA) {
                if (cq_head - cq_tail >= CQ) {   /* full (a relay running slower than the players) */
                    /* PORT CHANGE: drop the oldest block whose two slot statuses (u16 at +4 of each 0x700 block,
                     * the relay's 0x5024E4 / 0x502BE4) equal the next block's, so every status change reaches the
                     * relay. Measured: dropping the oldest outright lost the board's one-frame 0x41 (round lost)
                     * and left the relay in fight state 10 (relayfollow rfD relay f8258-f11199, relayjoin rjB
                     * f3972). Only if there is no such block is the oldest dropped. */
                    int k = cq_tail;
                    for (; k < cq_head - 1; k++) {
                        const uint8_t *a = cq_d[k % CQ], *b = cq_d[(k + 1) % CQ];
                        if (!memcmp(a + 4, b + 4, 2) && !memcmp(a + NL_BLOCK + 4, b + NL_BLOCK + 4, 2)) break;
                    }
                    if (k < cq_head - 1) {
                        for (int j = k; j > cq_tail; j--) { cq_e[j % CQ] = cq_e[(j - 1) % CQ]; memcpy(cq_d[j % CQ], cq_d[(j - 1) % CQ], NL_DATA); }
                    }
                    cq_tail++;
                }
                cq_e[cq_head % CQ] = get32(buf);
                memcpy(cq_d[cq_head % CQ], buf + 4, NL_DATA);
                cq_head++;
            }
            WakeAllConditionVariable(&cl_cv);
            LeaveCriticalSection(&cl_cs);
        }
        EnterCriticalSection(&cl_cs);
        cl_conn = 0; cl_s = INVALID_SOCKET; cl_ev.down = 1; cl_ev.up = 0; cq_head = cq_tail = 0; cl_order_have = 0;
        WakeAllConditionVariable(&cl_cv);
        LeaveCriticalSection(&cl_cs);
        closesocket(s);
        fprintf(stderr, "link: connection to the host lost\n");
        Sleep(250);
    }
}

void nl_client(const char *host, int port)
{
    wsa();
    InitializeCriticalSection(&cl_cs);
    InitializeCriticalSection(&cl_send);
    InitializeConditionVariable(&cl_cv);
    cl_started = 1;
    snprintf(cl_host, sizeof cl_host, "%s", host);
    cl_port = port;
    CloseHandle(CreateThread(NULL, 0, client_thread, NULL, 0, NULL));
}

int nl_connected(void) { EnterCriticalSection(&cl_cs); int c = cl_conn; LeaveCriticalSection(&cl_cs); return c; }

static void cl_msg(int type, const void *a, int na, const void *b, int nb)
{
    EnterCriticalSection(&cl_cs);
    SOCKET s = cl_s;
    LeaveCriticalSection(&cl_cs);
    if (s != INVALID_SOCKET) send_msg(s, &cl_send, type, a, na, b, nb);
}
void nl_ready(int mode) { uint8_t m = (uint8_t)mode; cl_msg(M_READY, &m, 1, NULL, 0); }
void nl_reset(void) { cl_msg(M_RESET, NULL, 0, NULL, 0); }
void nl_block(uint32_t gen, uint32_t e, const uint8_t *block)
{
    uint8_t h[8]; put32(h, gen); put32(h + 4, e);
    cl_msg(M_BLOCK, h, 8, block, NL_BLOCK);
}

void nl_colour_send(int side, const uint8_t choices[8])
{
    if (!cl_started) return;
    uint8_t b[9]; b[0] = (uint8_t)side; memcpy(b + 1, choices, 8);
    cl_msg(M_COLOUR, b, 9, NULL, 0);
}
int nl_colour_get(int side, uint8_t out[8])
{
    if (!cl_started) return 0;
    EnterCriticalSection(&cl_cs);
    int h = cl_colour_have[side & 1];
    if (h) memcpy(out, cl_colour[side & 1], 8);
    LeaveCriticalSection(&cl_cs);
    return h;
}

int nl_relay_order(uint32_t out[2])   /* PORT CHANGE: see netlink.h */
{
    if (!cl_started) return 0;
    EnterCriticalSection(&cl_cs);
    int h = cl_order_have;
    if (h) { out[0] = cl_order[0]; out[1] = cl_order[1]; }
    LeaveCriticalSection(&cl_cs);
    return h;
}

void nl_poll(NlEvents *ev)
{
    EnterCriticalSection(&cl_cs);
    *ev = cl_ev;
    cl_ev.up = cl_ev.down = cl_ev.reconnected = 0;
    LeaveCriticalSection(&cl_cs);
}

int nl_wait_up(int ms)
{
    DWORD t0 = GetTickCount();
    EnterCriticalSection(&cl_cs);
    while (!cl_ev.up && !cl_ev.down) {
        DWORD el = GetTickCount() - t0;
        if ((int)el >= ms) break;
        SleepConditionVariableCS(&cl_cv, &cl_cs, (DWORD)ms - el);
    }
    int r = cl_ev.up;
    LeaveCriticalSection(&cl_cs);
    return r;
}

int nl_take(uint32_t e, uint8_t *out, int ms)
{
    DWORD t0 = GetTickCount();
    int r = 0;
    EnterCriticalSection(&cl_cs);
    for (;;) {
        if (cl_ev.down || !cl_conn) { r = -1; break; }
        while (e != NL_ANY && cq_tail < cq_head && (int32_t)(cq_e[cq_tail % CQ] - e) < 0) cq_tail++;
        if (cq_tail < cq_head && (e == NL_ANY || cq_e[cq_tail % CQ] == e)) {
            memcpy(out, cq_d[cq_tail % CQ], NL_DATA);
            cq_tail++;
            r = 1;
            break;
        }
        DWORD el = GetTickCount() - t0;
        if ((int)el >= ms) break;
        SleepConditionVariableCS(&cl_cv, &cl_cs, (DWORD)ms - el);
    }
    LeaveCriticalSection(&cl_cs);
    return r;
}
