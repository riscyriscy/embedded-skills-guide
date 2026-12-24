/* The state machines of the sensor node, as tables.
 *
 * Two machines run in the node. The node machine, owned by the supervisor task, holds the state of
 * the whole product. The link machine, owned by the link task, holds the state of the frame on the
 * wire. Each cell of a table is one of three kinds: H, the event is handled and the cell names the
 * message that the handler sends and the next state; I, the event is ignored on purpose and the
 * cell says why; X, the event cannot happen in this state, and the product treats it as a fault. A
 * cell of no kind is a gap, and the program fails when it finds one.
 *
 * Usage: node_fsm matrix | edges | ignored | day | ops | bad | verybad
 *   matrix   prints both tables and the checks on them
 *   edges    prints the transitions, for the diagram of the machines
 *   ignored  prints the events that a state ignores on purpose, with the reasons
 *   others   run a scenario through the machines and print the trace, one line for each step:
 *            T time machine state event kind next | E source destination text | M from to text
 *            N actor text | R actor text (a reset)
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { K_NONE, K_H, K_I, K_X };
enum { SAME = 0xFE, RESUME = 0xFD };

typedef struct {
    const char *from, *to, *text;
} msg_t;
typedef struct {
    uint8_t kind, next;
    msg_t m[2];
} cell_t;

#define H1(next, a)                                                                                \
    {                                                                                              \
        K_H, next,                                                                                 \
        {                                                                                          \
            a,                                                                                     \
            {                                                                                      \
                0, 0, 0                                                                            \
            }                                                                                      \
        }                                                                                          \
    }
#define H2(next, a, b)                                                                             \
    {                                                                                              \
        K_H, next,                                                                                 \
        {                                                                                          \
            a, b                                                                                   \
        }                                                                                          \
    }
#define IGN(why)                                                                                   \
    {                                                                                              \
        K_I, SAME,                                                                                 \
        {                                                                                          \
            {"-", "-", why},                                                                       \
            {                                                                                      \
                0, 0, 0                                                                            \
            }                                                                                      \
        }                                                                                          \
    }
#define NEVER                                                                                      \
    {                                                                                              \
        K_X, SAME,                                                                                 \
        {                                                                                          \
            {"-", "-", "cannot happen"},                                                           \
            {                                                                                      \
                0, 0, 0                                                                            \
            }                                                                                      \
        }                                                                                          \
    }
#define MSG(from, to, text)                                                                        \
    {                                                                                              \
        from, to, text                                                                             \
    }

/* ---- the node machine ---- */
enum { N_BOOT, N_RUN, N_MAINT, N_UPDATE, N_DEGRADED, N_SAFE, NS };
enum {
    E_BOOT_OK,
    E_BOOT_LOOP,
    E_SELF_FAIL,
    E_FRAME,
    E_STATUS,
    E_HEAT,
    E_HEAT_END,
    E_OVERTEMP,
    E_UPDATE,
    E_UPDATE_OK,
    E_UPDATE_BAD,
    E_FAULT,
    NE
};
static const char *const NSTATE[NS] = {"BOOT", "RUN", "MAINT", "UPDATE", "DEGRADED", "SAFE"};
static const char *const NEVENT[NE] = {"BOOT_OK", "BOOT_LOOP", "SELF_FAIL",  "FRAME",
                                       "STATUS",  "HEAT",      "HEAT_END",   "OVERTEMP",
                                       "UPDATE",  "UPDATE_OK", "UPDATE_BAD", "FAULT"};

#define FEED   MSG("supervisor", "supervisor", "feed the watchdog")
#define REPLY  MSG("supervisor", "link", "status reply")
#define SEND   MSG("link", "gateway", "STATUS reply")
#define BUSY   MSG("link", "gateway", "NAK busy")
#define HOFF   MSG("supervisor", "heater", "heater off")
#define LOG(t) MSG("supervisor", "storage", t)

static const cell_t NODE[NS][NE] =
    {
        [N_BOOT] =
            {
                [E_BOOT_OK] = H2(N_RUN, MSG("supervisor", "sampler", "start"),
                                 MSG("supervisor", "link", "start")),
                [E_BOOT_LOOP] = H1(N_SAFE, MSG("supervisor", "link", "start, link only")),
                [E_SELF_FAIL] = H1(N_DEGRADED, LOG("log in RAM only")),
                [E_FRAME] = NEVER,
                [E_STATUS] = IGN("the link task is not running, the gateway asks again"),
                [E_HEAT] = IGN("the link task is not running"),
                [E_HEAT_END] = NEVER,
                [E_OVERTEMP] = NEVER,
                [E_UPDATE] = IGN("the link task is not running"),
                [E_UPDATE_OK] = NEVER,
                [E_UPDATE_BAD] = NEVER,
                [E_FAULT] = H1(N_DEGRADED, LOG("log the fault")),
            },
        [N_RUN] =
            {
                [E_BOOT_OK] = NEVER,
                [E_BOOT_LOOP] = NEVER,
                [E_SELF_FAIL] = NEVER,
                [E_FRAME] = H1(SAME, FEED),
                [E_STATUS] = H2(SAME, REPLY, SEND),
                [E_HEAT] = H2(N_MAINT, MSG("supervisor", "heater", "heater on, 10 min"),
                              MSG("supervisor", "sampler", "mark samples invalid")),
                [E_HEAT_END] = NEVER,
                [E_OVERTEMP] = H2(N_DEGRADED, HOFF, LOG("log heater fault")),
                [E_UPDATE] = H1(N_UPDATE, MSG("supervisor", "storage", "open the spare slot")),
                [E_UPDATE_OK] = NEVER,
                [E_UPDATE_BAD] = NEVER,
                [E_FAULT] = H1(N_DEGRADED, LOG("log the fault")),
            },
        [N_MAINT] =
            {
                [E_BOOT_OK] = NEVER,
                [E_BOOT_LOOP] = NEVER,
                [E_SELF_FAIL] = NEVER,
                [E_FRAME] = H1(SAME, FEED),
                [E_STATUS] = H2(SAME, REPLY, SEND),
                [E_HEAT] = H1(SAME, BUSY),
                [E_HEAT_END] = H2(N_RUN, HOFF, MSG("supervisor", "sampler", "samples valid")),
                [E_OVERTEMP] = H2(N_RUN, HOFF, LOG("log cut-off")),
                [E_UPDATE] = H1(SAME, BUSY),
                [E_UPDATE_OK] = NEVER,
                [E_UPDATE_BAD] = NEVER,
                [E_FAULT] = H2(N_DEGRADED, HOFF, LOG("log the fault")),
            },
        [N_UPDATE] =
            {
                [E_BOOT_OK] = NEVER,
                [E_BOOT_LOOP] = NEVER,
                [E_SELF_FAIL] = NEVER,
                [E_FRAME] = H1(SAME, FEED),
                [E_STATUS] = H2(SAME, REPLY, SEND),
                [E_HEAT] = H1(SAME, BUSY),
                [E_HEAT_END] = NEVER,
                [E_OVERTEMP] = NEVER,
                [E_UPDATE] = H1(SAME, BUSY),
                [E_UPDATE_OK] =
                    H1(N_BOOT, MSG("supervisor", "storage", "select the new slot, reset")),
                [E_UPDATE_BAD] = H1(RESUME, LOG("log the rejected image")),
                [E_FAULT] = H1(RESUME, LOG("abort the update")),
            },
        [N_DEGRADED] =
            {
                [E_BOOT_OK] = NEVER,
                [E_BOOT_LOOP] = NEVER,
                [E_SELF_FAIL] = NEVER,
                [E_FRAME] = H1(SAME, FEED),
                [E_STATUS] = H2(SAME, REPLY, SEND),
                [E_HEAT] = IGN("maintenance is refused while a fault is open"),
                [E_HEAT_END] = NEVER,
#ifndef DEMO_GAP
                [E_OVERTEMP] = H1(SAME, HOFF),
#endif
                [E_UPDATE] = H1(N_UPDATE, MSG("supervisor", "storage", "open the spare slot")),
                [E_UPDATE_OK] = NEVER,
                [E_UPDATE_BAD] = NEVER,
                [E_FAULT] = H1(SAME, LOG("log the fault")),
            },
        [N_SAFE] =
            {
                [E_BOOT_OK] = NEVER,
                [E_BOOT_LOOP] = NEVER,
                [E_SELF_FAIL] = NEVER,
                [E_FRAME] = IGN("sampling is off in safe mode"),
                [E_STATUS] = H2(SAME, REPLY, SEND),
                [E_HEAT] = IGN("maintenance is refused in safe mode"),
                [E_HEAT_END] = NEVER,
                [E_OVERTEMP] = H1(SAME, HOFF),
                [E_UPDATE] = H1(N_UPDATE, MSG("supervisor", "storage", "open the spare slot")),
                [E_UPDATE_OK] = NEVER,
                [E_UPDATE_BAD] = NEVER,
                [E_FAULT] = H1(SAME, LOG("log the fault")),
            },
};

/* ---- the link machine: one frame at a time ---- */
enum { L_IDLE, L_SENDING, L_WAIT_ACK, L_DOWN, LS };
enum { LE_FRAME, LE_TX_DONE, LE_ACK, LE_NAK, LE_TIMEOUT, LE_GIVEUP, LE_PROBE, LE_RX, LNE };
static const char *const LSTATE[LS] = {"IDLE", "SENDING", "WAIT_ACK", "DOWN"};
static const char *const LEVENT[LNE] = {"FRAME",   "TX_DONE", "ACK",   "NAK",
                                        "TIMEOUT", "GIVEUP",  "PROBE", "RX"};
enum { MAX_RETRY = 3 };

#define WIRE   MSG("link", "gateway", "frame")
#define RESEND MSG("link", "gateway", "frame again")
#define DONE   MSG("link", "process", "release the block")
#define QUEUE  MSG("link", "link", "keep the frame, drop the oldest if the pool is full")
#define UP     MSG("link", "link", "the link is up")
#define WAIT   MSG("link", "link", "nothing is outstanding")

static const cell_t LINK[LS][LNE] = {
    [L_IDLE] =
        {
            [LE_FRAME] = H1(L_SENDING, WIRE),
            [LE_TX_DONE] = NEVER,
            [LE_ACK] = IGN("a late ACK of a frame that was resent"),
            [LE_NAK] = IGN("nothing is outstanding"),
            [LE_TIMEOUT] = NEVER,
            [LE_GIVEUP] = NEVER,
            [LE_PROBE] = IGN("the link is up"),
            [LE_RX] = IGN("the link is up"),
        },
    [L_SENDING] =
        {
            [LE_FRAME] = H1(SAME, QUEUE),
            [LE_TX_DONE] = H1(L_WAIT_ACK, MSG("link", "link", "DMA done, wait for the ACK")),
            [LE_ACK] = IGN("an ACK cannot precede the end of the frame"),
            [LE_NAK] = IGN("an ACK cannot precede the end of the frame"),
            [LE_TIMEOUT] = H1(L_DOWN, MSG("link", "supervisor", "UART stuck, link down")),
            [LE_GIVEUP] = NEVER,
            [LE_PROBE] = IGN("the link is up"),
            [LE_RX] = IGN("the link is up"),
        },
    [L_WAIT_ACK] =
        {
            [LE_FRAME] = H1(SAME, QUEUE),
            [LE_TX_DONE] = NEVER,
            [LE_ACK] = H1(L_IDLE, DONE),
            [LE_NAK] = H1(L_SENDING, RESEND),
            [LE_TIMEOUT] = H1(L_SENDING, RESEND),
            [LE_GIVEUP] = H1(L_DOWN, MSG("link", "supervisor", "link down")),
            [LE_PROBE] = IGN("the link is up"),
            [LE_RX] = IGN("the link is up"),
        },
    [L_DOWN] =
        {
            [LE_FRAME] = H1(SAME, QUEUE),
            [LE_TX_DONE] = NEVER,
            [LE_ACK] = IGN("nothing is outstanding"),
            [LE_NAK] = IGN("nothing is outstanding"),
            [LE_TIMEOUT] = NEVER,
            [LE_GIVEUP] = NEVER,
            [LE_PROBE] = H1(SAME, MSG("link", "gateway", "probe")),
            [LE_RX] = H2(L_SENDING, MSG("link", "supervisor", "link up"),
                         MSG("link", "gateway", "oldest frame")),
        },
};

typedef struct {
    const char *name;
    int ns, ne, state, resume;
    const char *const *states, *const *events;
    const cell_t *cells;
} fsm_t;

static fsm_t node = {"node", NS, NE, N_BOOT, N_BOOT, NSTATE, NEVENT, &NODE[0][0]};
static fsm_t lnk = {"link", LS, LNE, L_IDLE, L_IDLE, LSTATE, LEVENT, &LINK[0][0]};
static int violations;
static int retries;
static int backlog, dropped, quiet, sent, last_ack;
enum { POOL = 6 };

/* Delivers one event to one machine and prints what the table says happens. */
#define OUT(...)                                                                                   \
    do {                                                                                           \
        if (!quiet)                                                                                \
            printf(__VA_ARGS__);                                                                   \
    } while (0)

/* A check of a requirement against what the scenario did. */
static void check(const char *req, int ok, const char *what, int value)
{
    printf("C %s %s %s: %d\n", req, ok ? "pass" : "FAIL", what, value);
    violations += !ok;
}

static void inject(fsm_t *f, int t, int ev, const char *src, const char *dst, const char *text)
{
    const cell_t *c = &f->cells[f->state * f->ne + ev];
    int next = c->next;
    char kind = c->kind == K_H ? 'H' : (c->kind == K_I ? 'I' : (c->kind == K_X ? 'X' : '?'));

    OUT("T %6d %s %s %s %c\n", t, f->name, f->states[f->state], f->events[ev], kind);
    OUT("E %s %s %s\n", src, dst, text);
    if (c->kind == K_NONE) {
        OUT("N %s no cell for %s in %s\n", dst, f->events[ev], f->states[f->state]);
        violations++;
        return;
    }
    if (c->kind == K_X) {
        OUT("N %s cannot happen in %s: fault handler\n", dst, f->states[f->state]);
        violations++;
        return;
    }
    if (c->kind == K_I) {
        OUT("N %s ignored: %s\n", dst, c->m[0].text);
        return;
    }
    for (int i = 0; i < 2 && c->m[i].from != 0; i++) {
        OUT("M %s %s %s\n", c->m[i].from, c->m[i].to, c->m[i].text);
    }
    if (next == RESUME) {
        next = f->resume;
    }
    if (next == SAME) {
        next = f->state;
    }
    if (f == &node && next == N_UPDATE) {
        f->resume = f->state;
    }
    OUT("S %s %s %s\n", f->name, f->states[f->state], f->states[next]);
    f->state = next;
}

static void wire(const char *src, const char *dst, const char *text)
{
    OUT("E %s %s %s\n", src, dst, text);
}

/* ---- the boot decision, REQ-010 ---- */
enum { R_POWER, R_WATCHDOG, R_UPDATE };
enum { LOOP_WINDOW_MS = 60000, LOOP_LIMIT = 3 };
typedef struct {
    int wdg_count;          /* watchdog resets in the last LOOP_WINDOW_MS */
    int kept;               /* entries of at_ms in use */
    int at_ms[LOOP_LIMIT];  /* times of the last watchdog resets, newest first */
} boot_rec_t;

/* The record lives in RAM that start-up does not clear, and the time comes from the RTC, which a
   reset does not stop. Three watchdog resets inside one minute give a reset loop. */
static int boot_decide(boot_rec_t *b, int reason, int now_ms, int log_ok)
{
    if (reason == R_WATCHDOG) {
        for (int i = LOOP_LIMIT - 1; i > 0; i--) {
            b->at_ms[i] = b->at_ms[i - 1];
        }
        b->at_ms[0] = now_ms;
        if (b->kept < LOOP_LIMIT) {
            b->kept++;
        }
    } else {
        b->kept = 0;
    }
    b->wdg_count = 0;
    for (int i = 0; i < b->kept; i++) {
        b->wdg_count += now_ms - b->at_ms[i] <= LOOP_WINDOW_MS;
    }
    if (b->wdg_count >= LOOP_LIMIT) {
        return E_BOOT_LOOP;
    }
    return log_ok ? E_BOOT_OK : E_SELF_FAIL;
}

static void power_up(int t, boot_rec_t *b, int reason, int log_ok, const char *why)
{
    static const char *const names[] = {"power on", "watchdog", "update"};
    int ev = boot_decide(b, reason, t, log_ok);

    node.state = N_BOOT;
    lnk.state = L_IDLE;
    retries = 0;
    printf("R supervisor reset, reason %s\n", names[reason]);
    printf("N supervisor boot record: %d watchdog reset(s) in the last minute, log %s\n",
           b->wdg_count, log_ok ? "good" : "damaged");
    inject(&node, t, ev, "supervisor", "supervisor",
           ev == E_BOOT_LOOP ? "3 watchdog resets in 60 s"
                             : (ev == E_SELF_FAIL ? "self-test failed: log CRC" : why));
}

/* ---- the link driver: counts the resends and decides between TIMEOUT and GIVEUP ---- */
static void frame_sent(int t)
{
    sent++;
    inject(&lnk, t + 19, LE_TX_DONE, "link", "link", "the DMA of 216 bytes is done");
}

static void ack_missing(int t)
{
    if (++retries > MAX_RETRY) {
        inject(&lnk, t, LE_GIVEUP, "link", "link", "3 resends, no ACK");
        backlog++;
    } else {
        inject(&lnk, t, LE_TIMEOUT, "link", "link", "no ACK in 30 ms");
    }
}

static void tick(int t)
{
    inject(&node, t, E_FRAME, "process", "supervisor", "frame ready");
    if (node.state != N_SAFE && node.state != N_BOOT) {
        int busy = lnk.state != L_IDLE;

        inject(&lnk, t, LE_FRAME, "process", "link", "frame queued");
        if (busy && ++backlog > POOL) {
            backlog = POOL;
            dropped++;
        }
    }
}

/* An ACK frees the block. The link task then sends the next queued frame, if there is one. */
static void ack(int t)
{
    retries = 0;
    inject(&lnk, t, LE_ACK, "gateway", "link", "ACK");
    last_ack = t;
    while (backlog > 0) {
        backlog--;
        t += 5;
        inject(&lnk, t, LE_FRAME, "link", "link", "next frame from the pool");
        frame_sent(t);
        t += 25;
        retries = 0;
        inject(&lnk, t, LE_ACK, "gateway", "link", "ACK");
    }
}

static void phase(const char *title)
{
    printf("P %s\n", title);
}

static void scenario_day(void)
{
    boot_rec_t b = {0};

    phase("Start");
    power_up(0, &b, R_POWER, 1, "self-test passed, log good");
    for (int t = 100; t <= 200; t += 100) {
        phase(t == 100 ? "A frame every 100 ms" : "The next frame");
        tick(t);
        frame_sent(t);
        ack(t + 25);
        if (t == 200) {
            phase("A command from the gateway");
            wire("gateway", "link", "STATUS?");
            inject(&node, 250, E_STATUS, "link", "supervisor", "status request");
        }
    }
    check("REQ-002", lnk.state == L_IDLE && last_ack < 300 - 50,
          "ms between the ACK of the last frame and the next tick", 300 - last_ack);
}

static void scenario_ops(void)
{
    boot_rec_t b = {0};

    power_up(0, &b, R_POWER, 1, "self-test passed, log good");
    phase("Weekly maintenance: heat the sensor element");
    wire("gateway", "link", "HEAT 10 min");
    inject(&node, 1000, E_HEAT, "link", "supervisor", "heat command");
    tick(1100);
    frame_sent(1100);
    ack(1125);
    wire("gateway", "link", "HEAT 10 min");
    inject(&node, 1200, E_HEAT, "link", "supervisor", "second heat command");
    phase("Ten minutes later");
    inject(&node, 601000, E_HEAT_END, "heater", "supervisor", "10 min elapsed");
    phase("Firmware update");
    wire("gateway", "link", "UPDATE begin");
    inject(&node, 602000, E_UPDATE, "link", "supervisor", "update begin");
    printf("N storage 68 chunks of 1 KiB written to the spare slot, CRC checked\n");
    inject(&node, 640000, E_UPDATE_OK, "storage", "supervisor", "image and signature verified");
    power_up(640500, &b, R_UPDATE, 1, "new image, self-test passed");
    printf("N supervisor 60 s later the image confirms itself, the old slot is released\n");
}

static void scenario_bad(void)
{
    boot_rec_t b = {0};

    power_up(0, &b, R_POWER, 1, "self-test passed, log good");
    phase("A lost ACK");
    tick(100);
    frame_sent(100);
    ack_missing(149);
    frame_sent(149);
    ack(175);
    phase("A frame that the gateway rejects");
    tick(200);
    frame_sent(200);
    inject(&lnk, 225, LE_NAK, "gateway", "link", "NAK, CRC error");
    frame_sent(225);
    ack(250);
    phase("The gateway stops answering");
    sent = 0;
    sent = 0;
    tick(300);
    frame_sent(300);
    ack_missing(349);
    frame_sent(349);
    ack_missing(398);
    tick(400);
    frame_sent(398);
    ack_missing(447);
    frame_sent(447);
    ack_missing(496);
    check("REQ-003", sent == 4, "transmissions of one frame before the link is down", sent);
    tick(500);
    quiet = 1;
    for (int t = 600; t <= 1400; t += 100) {
        tick(t);
    }
    quiet = 0;
    printf("N link ticks 600 to 1400 ms: the pool holds %d frames, %d dropped\n", backlog, dropped);
    check("REQ-004", backlog == POOL && dropped == 12 - POOL,
          "frames dropped in an outage of 1200 ms", dropped);
    phase("The link comes back");
    inject(&lnk, 1496, LE_PROBE, "link", "link", "probe timer, 1 s");
    inject(&lnk, 1500, LE_RX, "gateway", "link", "any valid frame from the gateway");
    backlog--;
    printf("N link the count of %d dropped frames goes into the next STATUS reply\n", dropped);
    frame_sent(1500);
    ack(1525);
    check("REQ-004", backlog == 0, "frames left in the pool after the drain", backlog);
    phase("The heater passes its limit");
    wire("gateway", "link", "HEAT 10 min");
    inject(&node, 2000, E_HEAT, "link", "supervisor", "heat command");
    inject(&node, 2600, E_OVERTEMP, "heater", "supervisor", "75 C exceeded");
    check("REQ-007", node.state == N_RUN, "the node is in RUN after the cut-off",
          node.state == N_RUN);
    phase("The sensor sticks");
    inject(&node, 3000, E_FAULT, "sampler", "supervisor", "ADC code 0x7FFF for 20 samples");
    inject(&node, 3100, E_HEAT, "link", "supervisor", "heat command");
    phase("An update that is rejected");
    wire("gateway", "link", "UPDATE begin");
    inject(&node, 4000, E_UPDATE, "link", "supervisor", "update begin");
    inject(&node, 4500, E_UPDATE_BAD, "storage", "supervisor", "signature check failed");
    check("REQ-008", node.state == N_DEGRADED,
          "the node is back in DEGRADED after a rejected update", node.state == N_DEGRADED);
}

/* ---- the watchdog rule, REQ-009 ---- */
enum { CHECKIN_MS = 100, LIMIT_MS = 300, SUPER_MS = 100, WDT_MS = 500 };

/* The time of the reset when a task stalls at stall_ms. The task checked in every CHECKIN_MS from
   time 0. The supervisor looks every SUPER_MS, offset by offset_ms, and feeds the watchdog only
   while the last check-in is at most LIMIT_MS old. */
static int reset_time(int stall_ms, int offset_ms, int *last_checkin, int *last_feed)
{
    *last_checkin = (stall_ms - 1) / CHECKIN_MS * CHECKIN_MS;
    *last_feed = offset_ms;
    for (int t = offset_ms; t - *last_checkin <= LIMIT_MS; t += SUPER_MS) {
        *last_feed = t;
    }
    return *last_feed + WDT_MS;
}

/* The longest time from a stall to the reset, over every stall time and supervisor offset. */
static int worst_reset_delay(void)
{
    int worst = 0, checkin, feed;
    for (int stall = 1000; stall < 1000 + CHECKIN_MS; stall++) {
        for (int offset = 0; offset < SUPER_MS; offset++) {
            int delay = reset_time(stall, offset, &checkin, &feed) - stall;
            worst = delay > worst ? delay : worst;
        }
    }
    return worst;
}

static void scenario_verybad(void)
{
    boot_rec_t b = {0};
    int t = 0;

    power_up(0, &b, R_POWER, 1, "self-test passed, log good");
    phase("A peripheral misbehaves");
    inject(&node, 2000, E_FAULT, "sampler", "supervisor", "ADC code 0x7FFF for 20 samples");
    phase("The node loses power and the log is damaged");
    power_up(3000, &b, R_POWER, 0, "-");
    phase("A task stalls, three times");
    for (int i = 0; i < 3; i++) {
        int stall = 5030 + i * 2000, checkin, feed;

        t = reset_time(stall, 0, &checkin, &feed);
        printf("N process stops checking in at %d ms, last check-in at %d ms\n", stall, checkin);
        printf("N supervisor feeds for the last time at %d ms\n", feed);
        printf("N watchdog fires at %d ms, %d ms after the last feed\n", t, WDT_MS);
        check("REQ-009", t - stall <= 1000, "ms from the stall to the reset", t - stall);
        power_up(t, &b, R_WATCHDOG, 0, "-");
    }
    check("REQ-009", worst_reset_delay() <= 1000, "worst ms from a stall to the reset",
          worst_reset_delay());
    check("REQ-010", node.state == N_SAFE, "the node is in SAFE after the third watchdog reset",
          node.state == N_SAFE);
    phase("Safe mode");
    inject(&node, t + 200, E_STATUS, "link", "supervisor", "status request");
    phase("Recovery by update");
    wire("gateway", "link", "UPDATE begin");
    inject(&node, t + 1000, E_UPDATE, "link", "supervisor", "update begin");
    printf("N storage new image written, the log area is formatted\n");
    inject(&node, t + 40000, E_UPDATE_OK, "storage", "supervisor", "image and signature verified");
    power_up(t + 40500, &b, R_UPDATE, 1, "new image, self-test passed");
}

/* ---- the tables and the checks on them ---- */
static int check_table(const fsm_t *f, int verbose)
{
    int gaps = 0, handled = 0, ignored = 0, never = 0;

    if (verbose) {
        printf("%s machine: %d states, %d events\n", f->name, f->ns, f->ne);
    }
    for (int s = 0; s < f->ns; s++) {
        char row[64];
        char *p = row;
        for (int e = 0; e < f->ne; e++) {
            const cell_t *c = &f->cells[s * f->ne + e];
            *p++ = c->kind == K_H ? 'H' : (c->kind == K_I ? 'I' : (c->kind == K_X ? 'X' : '.'));
            handled += c->kind == K_H;
            ignored += c->kind == K_I;
            never += c->kind == K_X;
            if (c->kind == K_NONE) {
                gaps++;
                printf("gap: %s machine, state %s, event %s has no cell\n", f->name, f->states[s],
                       f->events[e]);
            }
        }
        *p = '\0';
        if (verbose) {
            printf("  %-9s %s\n", f->states[s], row);
        }
    }
    if (verbose) {
        printf("  events:   ");
        for (int e = 0; e < f->ne; e++) {
            printf("%c", "0123456789abcdef"[e]);
        }
        printf("\n");
        for (int e = 0; e < f->ne; e++) {
            printf("    %c = %s\n", "0123456789abcdef"[e], f -> events[e]);
        }
    }
    /* every state must have a way out, and every event must be handled somewhere */
    int no_exit = 0, unused = 0;
    for (int s = 0; s < f->ns; s++) {
        int exits = 0;
        for (int e = 0; e < f->ne; e++) {
            const cell_t *c = &f->cells[s * f->ne + e];
            exits += c->kind == K_H && c->next != SAME && c->next != s;
        }
        if (exits == 0) {
            no_exit++;
            printf("no exit: %s machine, state %s\n", f->name, f->states[s]);
        }
    }
    for (int e = 0; e < f->ne; e++) {
        int any = 0;
        for (int s = 0; s < f->ns; s++) {
            any += f->cells[s * f->ne + e].kind == K_H;
        }
        if (!any) {
            unused++;
            printf("unused: %s machine, event %s is handled in no state\n", f->name, f->events[e]);
        }
    }
    printf("%s machine: %d cells, %d handled, %d ignored, %d cannot happen, %d gaps, "
           "%d states without an exit, %d unused events\n",
           f->name, f->ns * f->ne, handled, ignored, never, gaps, no_exit, unused);
    return gaps + no_exit + unused;
}

/* One line for each handled cell that changes the state: machine, from, to, event. */
static void edge_list(const fsm_t *f)
{
    for (int s = 0; s < f->ns; s++) {
        for (int e = 0; e < f->ne; e++) {
            const cell_t *c = &f->cells[s * f->ne + e];
            if (c->kind == K_H && c->next != SAME && c->next != s) {
                printf("%s %s %s %s\n", f->name, f->states[s],
                       c->next == RESUME ? "RESUME" : f->states[c->next], f->events[e]);
            }
        }
    }
}

static void ignored_list(const fsm_t *f)
{
    for (int s = 0; s < f->ns; s++) {
        for (int e = 0; e < f->ne; e++) {
            const cell_t *c = &f->cells[s * f->ne + e];
            if (c->kind == K_I) {
                printf("  %s %-8s %-9s %s\n", f->name, f->states[s], f->events[e], c->m[0].text);
            }
        }
    }
}

int main(int argc, char **argv)
{
    const char *mode = argc > 1 ? argv[1] : "";

    if (strcmp(mode, "matrix") == 0) {
        int bad = check_table(&node, 1) + check_table(&lnk, 1);
        return bad != 0;
    }
    if (strcmp(mode, "edges") == 0) {
        edge_list(&node);
        edge_list(&lnk);
        return 0;
    }
    if (strcmp(mode, "ignored") == 0) {
        ignored_list(&node);
        ignored_list(&lnk);
        return 0;
    }
    if (strcmp(mode, "day") == 0) {
        scenario_day();
    } else if (strcmp(mode, "ops") == 0) {
        scenario_ops();
    } else if (strcmp(mode, "bad") == 0) {
        scenario_bad();
    } else if (strcmp(mode, "verybad") == 0) {
        scenario_verybad();
    } else {
        fprintf(stderr, "usage: node_fsm matrix | edges | ignored | day | ops | bad | verybad\n");
        return 2;
    }
    printf("F %s node %s link %s backlog %d dropped %d violations %d\n", mode, NSTATE[node.state],
           LSTATE[lnk.state], backlog, dropped, violations);
    return violations != 0;
}
