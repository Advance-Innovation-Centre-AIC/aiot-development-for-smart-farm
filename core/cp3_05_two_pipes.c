/*
 * cp3_05_two_pipes.c -- หลักการ 3.5: ค่าเดียวกัน สองท่อ
 * (One value, two pipes: BENTO Scene's paired board against the class
 * broker)
 *
 * ท่อ 1 = mqtt ไปที่ BENTO Scene ในโน้ตบุ๊กของเราเอง (SCENE_IP) ด้วยชื่อ
 * ผู้ใช้กับรหัสของบอร์ดที่จับคู่ใน Scene (USER1 PASS1 ไม่ใช่บัญชีของ
 * broker ห้องเรียน) ท่อ 2 = mqtt ไปที่ broker.bentoedge.com ด้วยบัญชี
 * จริงของเรา (USERNAME PASSWORD) ส่งใบเดียวกันทีละท่อ ท่อละ STAGE_MS
 * แล้วตัดสาย ไม่ตั้ง WiFi = เห็นใบที่ "จะ" วิ่งในแต่ละท่อ หมุน VR1 =
 * ค่าที่ส่ง ใบอยู่ที่ bento/<ชื่อผู้ใช้>/core/pipes (ท่อ 2) และ
 * demo/core/pipes (ท่อ 1)
 *
 * ไฟล์ C นี้ไม่มี TLS: ไลบรารี C ยังไม่รองรับ จึงเล่นซองเปิดกับซองปิด
 * ผนึกเทียบกันไม่ได้ ท่อ 2 ใช้พอร์ต 1884 แบบไม่เข้ารหัสพร้อมบัญชี
 * (ไฟล์ .py ใช้ TLS พอร์ต 8886) ท่อ 1 ต้องจับคู่บอร์ดใน Scene แบบ Plain
 * ใช้พอร์ตแบบไม่เข้ารหัสของแผง Connect a board (ปกติ 1883) ถ้าเปิด TLS
 * ไฟล์นี้บอกบนจอแล้วไม่ต่อ อยากเห็นซองปิดผนึกจริงให้รันไฟล์ .py บอร์ด
 * ห้ามเอาชื่อผู้ใช้หรือรหัสผ่านจริงของ broker ห้องเรียนใส่ท่อ 1 และห้าม
 * ส่งของลับในท่อใดเลย
 * บัญชีท่อ 2: ชื่อผู้ใช้ดูที่ /me รหัสผ่านใช้รหัสบนบัตร ถ้าไม่ได้รับบัตร
 * บัตรหาย หรือลืม ให้กด ขอรหัสผ่าน MQTT ใหม่ ที่ /me (ได้รหัสใหม่ แสดง
 * ครั้งเดียว รหัสเดิมใช้ไม่ได้ทันที) ห้ามเก็บรหัสจริงลงไฟล์
 *
 * Pipe 1 is mqtt to BENTO Scene on your own laptop (SCENE_IP), with the
 * user name and password of the board paired in Scene (USER1 PASS1, not
 * an account of the class broker). Pipe 2 is mqtt to broker.bentoedge.com
 * with your real account (USERNAME PASSWORD). The same message goes
 * through one pipe at a time, STAGE_MS each, and the link is closed in
 * between. Without WiFi settings the program shows the message each
 * pipe would carry. Turn VR1 to change the value sent. The messages go
 * to bento/<user name>/core/pipes (pipe 2) and demo/core/pipes (pipe 1).
 *
 * This C file has no TLS: the C library cannot do it yet, so the open
 * envelope and the sealed one cannot be compared here. Pipe 2 uses port
 * 1884, not encrypted, with the account (the .py uses TLS on port 8886).
 * Pipe 1 needs the board paired in Scene in Plain mode, on the plain
 * port of the Connect a board panel (normally 1883); if USE_TLS1 is set
 * to true the screen says so and nothing connects. To see the sealed
 * envelope, run the .py on the board. Never put the real user name or
 * password of the class broker into pipe 1, and send no secrets through
 * either pipe.
 * Pipe 2's account: the user name is shown at /me; the password is the
 * one on the card the teacher hands out. If you got no card, lost it or
 * forgot it, press "ขอรหัสผ่าน MQTT ใหม่" at /me (the new password
 * shows once and the old one stops working at once). Never save the
 * real password into a file you hand in.
 *
 * Twin of cp3_05_two_pipes.py
 * (aiot-development-for-smart-farm/core/cp3_05_two_pipes.py).
 * Style: CLEAN_C.md.
 * Differs from the original:
 *   - There is no TLS in the C library (BENTO_MQTT_F_TLS answers
 *     BENTO_E_UNSUPPORTED). Pipe 2 uses PORT = 1884 with no TLS where
 *     the .py uses 8886 with tls=True, and the .py has no USE_TLS
 *     setting for it, so this file has none either. The screen says
 *     "ไม่เข้ารหัส: C ยังไม่มี TLS" on pipe 2's card. Pipe 1 keeps
 *     USE_TLS1 and PORT1, but USE_TLS1 must stay false (PORT1 is the
 *     plain port, 1883, not the .py's 8883): a board paired TLS-only
 *     in Scene cannot connect from C.
 *   - The client id of pipe 2 is (USERNAME + "-pipe") cut to 23
 *     characters, the length the C library takes; the .py cuts at 31.
 *     There is one connect per pipe, as in the .py, no retry.
 *   - The .py tells "cannot reach" (OSError) from "refused" (False);
 *     the C library answers a failed connect with one status for both,
 *     so each pipe has one line that names both causes.
 *   - ui.volume has no hasattr test: a board without it answers
 *     BENTO_E_UNSUPPORTED, which is skipped as the .py skips the line.
 *   - json.dumps is snprintf with the keys in the order the .py writes
 *     them; MicroPython's dict may print them in another order, which
 *     a JSON reader does not see.
 *   - mqtt.publish raises OSError only when the link is down; here the
 *     link is asked just before, and a refused publish is its False.
 *   - mqtt.disconnect runs only for a client that was opened; one
 *     still open after a Stop during the connect steps is closed too.
 *   - wifi.* and mqtt.* print console lines of their own; here the
 *     program prints the ones C can know (connecting, connected,
 *     disconnected), not the radio's result codes.
 *   - The tune table keeps only the tunes this program plays.
 *   - In the BENTO Emulator, Edge AI/MQTT from C is not available yet:
 *     the program says so and runs offline, as the .py does.
 */
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "bento_mqtt.h"
#include "bento_pots.h"
#include "bento_runtime.h"
#include "bento_time.h"
#include "bento_wifi.h"

/* ---- แก้ก่อนรัน: settings (MISRA deviation CT02) ---- */
/* Left as they are, nothing is sent: the screen shows the message each
 * pipe would carry. WIFI_SSID, WIFI_PASS: your Hotspot. USERNAME is
 * from broker.bentoedge.com/me (all lower case); PASSWORD is the one on
 * the card (no card: press "ขอรหัสผ่าน MQTT ใหม่" at /me). Never save
 * the real password into a file you hand in: put the placeholder back
 * first. */
static const char WIFI_SSID[] = "<ชื่อ Hotspot ของกลุ่ม>";
static const char WIFI_PASS[] = "<รหัส Hotspot ของกลุ่ม>";
enum {
    SEND_MS = 5000,   /* send a value this often */
    STAGE_MS = 60000, /* each pipe plays this long (pipe 1, then 2) */
    SPEAKER = 40,     /* speaker volume, 0-100 % */
    VOLUME = 25       /* tone velocity, 0-127 (about 20 %) */
};

/* Pipe 1 (open envelope): mqtt to BENTO Scene on your own laptop,
 * same Hotspot as the board. */
/* The laptop's IP that runs BENTO Scene (empty = nothing is sent). */
static const char SCENE_IP[] = "";
/* The C library has no TLS: pair the board in Scene in Plain mode and
 * keep this false (the .py has True here: Scene 0.7.2 pairs TLS only
 * by default). True makes the program stop on pipe 1 and say so. */
static const bool USE_TLS1 = false;
/* The plain port of Scene's Connect a board panel (normally 1883;
 * the .py uses the TLS port, normally 8883). */
static const uint16_t PORT1 = 1883U;
/* Scene takes only a paired board: press Pair a board in Scene, or
 * copy the two values from its Connect a board panel into these two
 * lines. (Not an account of the class broker: never put the real one
 * here.) */
static const char USER1[] = "<ชื่อผู้ใช้จาก Scene>";
static const char PASS1[] = "<รหัสจาก Scene>";
/* the placeholders above, as the check compares them */
static const char USER1_UNSET[] = "<ชื่อผู้ใช้จาก Scene>";
static const char PASS1_UNSET[] = "<รหัสจาก Scene>";
static const char CLIENT_ID1[] = "pipe-demo";
static const char TOPIC1[] = "demo/core/pipes";

/* Pipe 2: mqtt to the class broker with your real account. The C
 * library has no TLS yet: port 1884, plain, with the account (the .py
 * uses port 8886 with TLS, fixed there). */
static const char USERNAME[] = "<ชื่อผู้ใช้>";
static const char PASSWORD[] = "<รหัสผ่านบนบัตร>";
/* the placeholders above, as the check compares them */
static const char USER_UNSET[] = "<ชื่อผู้ใช้>";
static const char PASS_UNSET[] = "<รหัสผ่านบนบัตร>";
/* The course's BENTO Edge Broker: leave it. */
static const char BROKER[] = "broker.bentoedge.com";
static const uint16_t PORT = 1884U;
/* CLIENT_ID = (USERNAME + "-pipe") cut to 23, built in main() */
/* TOPIC = "bento/" + USERNAME + "/core/pipes", built in main() */
/* ---- end of settings ---- */

enum {
    LOOP_MS = 100 /* look at the clock this often */
};

/* The network. */
enum {
    KEEPALIVE_S = 60,
    WIFI_SLICE_MS = 50, /* ask the join this often */
    MQTT_SLICE_MS = 20, /* ask the broker connect this often */
    NAME_BYTES = 80,    /* USERNAME and "-pipe", before the cut */
    CLIENT_CHARS = 23,  /* the longest client id the library takes */
    CLIENT_BYTES = 24,  /* and its NUL */
    TOPIC_BYTES = 96,   /* "bento/" + 64 + "/core/pipes" */
    BODY_BYTES = 160,   /* the JSON message with a 64-byte id and any int32_t */
    TEXT_BYTES = 96,    /* a line on screen with any int32_t */
    PIPE_COUNT = 2
};

/* Measuring. */
enum {
    PERCENT = 100,
    ADC_FULL = 4095, /* pots.read() at the right end */
    VR1 = 0
};

/* Sound. */
enum {
    NOTE_MS = 90,
    NOTE_GAP_MS = 100,
    TUNE_NOTES_MAX = 3
};

typedef enum {
    TUNE_START = 0,
    TUNE_GOOD,
    TUNE_BAD
} tune_t;

/* Screen layout. */
enum {
    MARGIN_X = 12,
    TITLE_Y = 6,
    TOP_Y = 12,
    MQTT_X = 380,
    LINK_LED_X = 430,
    LINK_LED_SIZE = 20,
    LINK_X = 458,
    CARD_Y = 44,
    CARD_H = 294,
    PIPE1_W = 380,
    PIPE2_X = 402,
    PIPE2_W = 378,
    CARD_TEXT_X = 12,
    CARD_TEXT_Y = 6,
    CARD_RADIUS = 12,
    PIPE1_TEXT_X = 28,
    PIPE2_TEXT_X = 418,
    WARNING_Y = 76,
    WIRE_TITLE_Y = 116,
    WIRE_Y = 148,
    PIPE_LINE_Y = 290,
    PIPE_NOTE_Y = 250,
    NOTE_Y = 352,
    FONT_THAI = 20, /* Thai keeps its strokes from 20 px */
    FONT_TINY = 14,
    FONT_SMALL = 16,
    FONT_TITLE = 24,
    SETTLE_MS = 200 /* let the cleared screen settle */
};

/* Colours, 0xRRGGBB. */
enum {
    COL_TEXT = 0xE8EAED,
    COL_DIM = 0x9AA3AF,
    COL_CARD = 0x171B22,
    COL_OK = 0x30A46C,
    COL_WARN = 0xF5A623,
    COL_BAD = 0xE5484D,
    COL_INFO = 0x4A9EFF
};

typedef struct {
    int16_t x;
    int16_t y;
} point_t;

/* Where the Emulator's "no MQTT from C" line sits: on space that shows
 * nothing at that point of the run. */
enum {
    GAP_X = 28,
    GAP_Y = 200,
    GAP_W = 352 /* the line wraps inside its card */
};

typedef struct {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
} rect_t;

/* One pipe's widgets: the message as it travels, and its state line. */
typedef struct {
    bento_ui_id_t wire;
    bento_ui_id_t line;
} pipe_view_t;

/* The widgets the program changes after building the screen. */
typedef struct {
    bento_ui_t *ui;
    bento_ui_id_t led;
    bento_ui_id_t link;
    pipe_view_t pipe[PIPE_COUNT];
    bento_ui_id_t note;
} pipes_screen_t;

/* What one pipe connects with. */
typedef struct {
    const char *host;
    const char *client_id;
    const char *user;
    const char *pass;
    const char *topic;
    const char *failed; /* the line when the connect did not pass */
    uint16_t port;
} pipe_conf_t;

/* The broker client and the names built from USERNAME. */
typedef struct {
    uint32_t broker; /* 0 = no client */
    char client_id[CLIENT_BYTES];
    char topic[TOPIC_BYTES];
    bool gap_shown; /* the Emulator line is on screen */
} link_t;

/* What one pipe's sending loop keeps. */
typedef struct {
    int32_t made; /* messages made */
    int32_t sent; /* messages the pipe took */
    uint32_t start_ms;
    uint32_t send_ms;
} stage_t;

/* The one place a layout number narrows to the API's int16_t. */
static int16_t px(int32_t value)
{
    return (int16_t)value;
}

static bento_status_t check_running(bento_status_t status)
{
    bento_status_t result = status;

    if ((result == BENTO_OK) && !bento_runtime_is_running()) {
        result = BENTO_E_CANCELLED;
    }
    return result;
}

static bento_status_t sleep_ms(uint32_t ms)
{
    return check_running(bento_time_sleep_ms(ms));
}

/* A screen refresh whose events nobody reads. */
static void present(bento_ui_t *ui)
{
    bento_ui_event_t events[BENTO_UI_POLL_EVENTS_MAX];
    uint32_t count = 0U;

    /* ui.poll() answers no events when it fails, and this program
     * reads none */
    (void)bento_ui_poll(ui, events, BENTO_UI_POLL_EVENTS_MAX, &count,
                        NULL);
}

static void set_text(bento_ui_t *ui, bento_ui_id_t widget,
                     const char *text)
{
    /* a setter's refusal was ignored before too (modui.c) */
    (void)bento_ui_set_text(ui, widget, text, (uint32_t)strlen(text));
}

/* Plays a tune note by note, 100 ms apart. */
static bento_status_t beep(bento_ui_t *ui, tune_t tune)
{
    static const uint8_t notes[][TUNE_NOTES_MAX] = {
        {72U, 79U, 0U}, {72U, 79U, 84U}, {84U, 76U, 0U}};
    static const uint32_t note_count[] = {2U, 3U, 2U};
    const uint32_t count = note_count[tune];
    bento_status_t status = BENTO_OK;
    uint32_t i;

    for (i = 0U; (i < count) && (status == BENTO_OK); i++) {
        /* ui.tone() sends and waits for no answer (modui.c) */
        (void)bento_ui_sfx_tone(ui, notes[tune][i],
                                (uint8_t)BENTO_UI_WAVE_SINE,
                                (uint8_t)VOLUME, (uint16_t)NOTE_MS);
        status = sleep_ms((uint32_t)NOTE_GAP_MS);
    }
    return status;
}

/* VR1 as 0-100 %: the value sent. */
static bento_status_t read_soil(int32_t *percent)
{
    uint16_t raw = 0U;
    const bento_status_t status = bento_pots_read(VR1, &raw);

    *percent = ((int32_t)raw * PERCENT) / ADC_FULL;
    return status;
}

static bento_status_t add_label(bento_ui_t *ui, const char *text,
                                point_t at, uint32_t color,
                                int32_t font_px, bento_ui_id_t *out)
{
    bento_ui_widget_args_t args;

    bento_ui_widget_args_init(&args);
    args.text = text;
    args.text_len = (uint32_t)strlen(text);
    args.x = at.x;
    args.y = at.y;
    args.color = color;
    args.font_px = font_px;
    return bento_ui_label_create(ui, &args, out);
}

/* A card: a dark box with a grey edge and a blue title. */
static bento_status_t add_card(bento_ui_t *ui, rect_t box,
                               const char *title)
{
    bento_ui_widget_args_t args;
    bento_ui_id_t unused;
    const point_t at = {px(box.x + CARD_TEXT_X),
                        px(box.y + CARD_TEXT_Y)};
    bento_status_t status;

    bento_ui_widget_args_init(&args);
    args.x = box.x;
    args.y = box.y;
    args.w = box.w;
    args.h = box.h;
    args.color = COL_CARD;
    args.min_val = COL_DIM;
    args.max_val = CARD_RADIUS;
    args.font_px = 1;
    status = bento_ui_panel_create(ui, &args, &unused);
    if (status == BENTO_OK) {
        status = add_label(ui, title, at, COL_INFO, FONT_THAI, &unused);
    }
    return status;
}

static bento_status_t add_header(pipes_screen_t *screen)
{
    bento_ui_widget_args_t args;
    bento_ui_id_t unused;
    const point_t title_at = {MARGIN_X, TITLE_Y};
    const point_t mqtt_at = {MQTT_X, TOP_Y};
    const point_t link_at = {LINK_X, TOP_Y};
    bento_status_t status =
        add_label(screen->ui, "ค่าเดียวกัน สองท่อ", title_at, COL_TEXT,
                  FONT_TITLE, &unused);

    if (status == BENTO_OK) {
        status = add_label(screen->ui, "MQTT", mqtt_at, COL_DIM,
                           FONT_SMALL, &unused);
    }
    bento_ui_widget_args_init(&args);
    args.x = LINK_LED_X;
    args.y = TOP_Y;
    args.w = LINK_LED_SIZE;
    args.h = LINK_LED_SIZE;
    args.color = COL_OK;
    if (status == BENTO_OK) {
        status = bento_ui_led_create(screen->ui, &args, &screen->led);
    }
    if (status == BENTO_OK) {
        status = add_label(screen->ui, "ออฟไลน์", link_at, COL_DIM,
                           FONT_THAI, &screen->link);
    }
    return status;
}

/* One pipe's card: its warning line, the wire and the state line. */
static bento_status_t add_pipe_card(pipes_screen_t *screen, int32_t k,
                                    const char *title,
                                    const char *warning,
                                    uint32_t warning_color)
{
    const int16_t x = (k == 0) ? PIPE1_TEXT_X : PIPE2_TEXT_X;
    const rect_t box = {(k == 0) ? MARGIN_X : PIPE2_X, CARD_Y,
                        (k == 0) ? PIPE1_W : PIPE2_W, CARD_H};
    const point_t warning_at = {x, WARNING_Y};
    const point_t title_at = {x, WIRE_TITLE_Y};
    const point_t wire_at = {x, WIRE_Y};
    const point_t line_at = {x, PIPE_LINE_Y};
    bento_ui_id_t unused;
    bento_status_t status = add_card(screen->ui, box, title);

    if (status == BENTO_OK) {
        status = add_label(screen->ui, warning, warning_at,
                           warning_color, FONT_THAI, &unused);
    }
    if (status == BENTO_OK) {
        status =
            add_label(screen->ui, "ใบที่วิ่งในสาย (ตัวอักษรตรง ๆ):", title_at,
                      COL_DIM, FONT_THAI, &unused);
    }
    if (status == BENTO_OK) {
        status = add_label(screen->ui, " ", wire_at, COL_TEXT,
                           FONT_SMALL, &screen->pipe[k].wire);
    }
    if (status == BENTO_OK) {
        status = add_label(screen->ui, " ", line_at, COL_DIM,
                           FONT_SMALL, &screen->pipe[k].line);
    }
    return status;
}

/* Pipe 2 says in so many words what the .py's TLS pipe does not
 * have here. */
static bento_status_t add_pipe_two_note(bento_ui_t *ui)
{
    const point_t at = {PIPE2_TEXT_X, PIPE_NOTE_Y};
    bento_ui_id_t unused;

    return add_label(ui, "ไฟล์ .py ใช้ TLS พอร์ต 8886 (ซองปิดผนึก)", at,
                     COL_DIM, FONT_SMALL, &unused);
}

static bento_status_t build_screen(pipes_screen_t *screen)
{
    const point_t note_at = {MARGIN_X, NOTE_Y};
    bento_status_t status = bento_ui_screen_default(screen->ui);

    if (status == BENTO_OK) {
        status = sleep_ms((uint32_t)SETTLE_MS);
    }
    if (status == BENTO_OK) {
        status = add_header(screen);
    }
    if (status == BENTO_OK) {
        status = add_pipe_card(screen, 0, "ท่อ 1: Scene ของเรา",
                               "ไม่เข้ารหัส: ใครก็อ่านได้", COL_BAD);
    }
    if (status == BENTO_OK) {
        status = add_pipe_card(screen, 1, "ท่อ 2: broker ห้อง พอร์ต 1884",
                               "ไม่เข้ารหัส: C ยังไม่มี TLS", COL_BAD);
    }
    if (status == BENTO_OK) {
        status = add_pipe_two_note(screen->ui);
    }
    if (status == BENTO_OK) {
        status = add_label(screen->ui, "หมุน VR1 = ค่าที่ส่ง", note_at,
                           COL_DIM, FONT_THAI, &screen->note);
    }
    if (status == BENTO_OK) {
        present(screen->ui);
    }
    return status;
}

/* One label's colour and text, then onto the screen; only when
 * something happened. */
static void show(bento_ui_t *ui, bento_ui_id_t label, const char *text,
                 uint32_t color)
{
    /* the widget setters ignore a refusal, as modui.c does */
    (void)bento_ui_set_color(ui, label, color);
    set_text(ui, label, text);
    present(ui);
}

/* Pipe 1's MQTT light: on = linked to the broker, dim = offline. */
static void show_link(const pipes_screen_t *screen, bool online)
{
    (void)bento_ui_set_value(screen->ui, screen->led, online ? 1 : 0);
    show(screen->ui, screen->link, online ? "เชื่อมต่อแล้ว" : "ออฟไลน์",
         online ? COL_OK : COL_DIM);
}

/* Asks the started join every WIFI_SLICE_MS until it ends. */
static bento_status_t wait_connect(void)
{
    bento_status_t status = BENTO_OK;
    bool waiting = true;

    while (waiting) {
        status = bento_wifi_connect_poll();
        waiting = status == BENTO_E_IN_PROGRESS;
        if (waiting) {
            status = sleep_ms((uint32_t)WIFI_SLICE_MS);
            waiting = status == BENTO_OK;
        }
    }
    if (status == BENTO_E_CANCELLED) {
        (void)bento_wifi_connect_cancel(); /* answers BENTO_OK always */
    }
    return status;
}

/* wifi.ip() is "0.0.0.0" while there is no address. */
static bool has_address(void)
{
    char text[BENTO_WIFI_IPV4_TEXT_MAX];
    uint32_t address = 0U;
    uint32_t length = 0U;
    bool known =
        (bento_wifi_ip(BENTO_WIFI_IF_ANY, &address) == BENTO_OK) &&
        (bento_wifi_ipv4_format(address, text, sizeof(text), &length) ==
         BENTO_OK);

    if (known) {
        (void)printf("[WiFi] Connected! IP=%s\n", text);
    }
    return known && (strcmp(text, "0.0.0.0") != 0);
}

/* wifi.connect() and an address: *joined false is the original's
 * False; any other failure ends the run, as its OSError does. The
 * binding saves the network after a join, so the twin asks for that
 * too. */
static bento_status_t connect_wifi(bool *joined)
{
    bento_wifi_connect_params_t params;
    bento_status_t status;

    bento_wifi_connect_params_init(&params);
    params.ssid = WIFI_SSID;
    params.ssid_len = (uint32_t)strlen(WIFI_SSID);
    params.pass = WIFI_PASS;
    params.pass_len = (uint32_t)strlen(WIFI_PASS);
    params.flags = BENTO_WIFI_F_SAVE_CREDS;
    (void)printf("[WiFi] Connecting...\n");
    status = bento_wifi_connect_start(&params);
    if (status == BENTO_OK) {
        status = wait_connect();
    }
    *joined = (status == BENTO_OK) && has_address();
    if ((status == BENTO_E_TIMEOUT) || (status == BENTO_E_FAILED)) {
        status = BENTO_OK;
    }
    return status;
}

/* Asks the started connect every MQTT_SLICE_MS until it ends. */
static bento_status_t wait_broker(uint32_t broker)
{
    bento_status_t status = BENTO_OK;
    bool waiting = true;

    while (waiting) {
        status = sleep_ms((uint32_t)MQTT_SLICE_MS);
        if (status == BENTO_OK) {
            status = bento_mqtt_open_poll(broker);
        }
        waiting = status == BENTO_E_IN_PROGRESS;
    }
    return status;
}

/* (USERNAME + "-pipe")[:23]: the .py cuts at 31, the C library takes 23. */
static void build_client_id(char *client_id)
{
    char full[NAME_BYTES];
    size_t len;

    (void)snprintf(full, sizeof(full), "%s-pipe", USERNAME);
    len = strlen(full);
    if (len > (size_t)CLIENT_CHARS) {
        len = (size_t)CLIENT_CHARS;
    }
    (void)memcpy(client_id, full, len);
    client_id[len] = '\0';
}

/* One connect for a pipe, as in the .py (more than 15 in a minute
 * with the same client id is blocked for 5 minutes). *linked is its
 * True, *no_mqtt the Emulator's missing client. Only Stop is an
 * error. */
static bento_status_t open_pipe(const pipe_conf_t *conf, link_t *link,
                                bool *linked, bool *no_mqtt)
{
    bento_mqtt_config_t config;
    bento_status_t status;

    bento_mqtt_config_init(&config);
    config.host = conf->host;
    config.host_len = (uint32_t)strlen(conf->host);
    config.port = conf->port;
    config.keepalive_s = (uint16_t)KEEPALIVE_S;
    config.client_id = conf->client_id;
    config.client_id_len = (uint32_t)strlen(conf->client_id);
    config.user = conf->user;
    config.user_len = (uint32_t)strlen(conf->user);
    config.pass = conf->pass;
    config.pass_len = (uint32_t)strlen(conf->pass);
    (void)printf("[MQTT] Connecting to %s:%" PRIu32 " ...\n", conf->host,
                 (uint32_t)conf->port);
    status = bento_mqtt_open_start(&config, &link->broker);
    if (status == BENTO_OK) {
        status = wait_broker(link->broker);
    }
    *linked = status == BENTO_OK;
    *no_mqtt = status == BENTO_E_UNSUPPORTED;
    if (*linked) {
        (void)printf("[MQTT] Connected to %s:%" PRIu32 " as '%s'\n",
                     conf->host, (uint32_t)conf->port, conf->client_id);
    } else if ((status != BENTO_E_CANCELLED) && (link->broker != 0U)) {
        (void)bento_mqtt_close(link->broker); /* frees it, any state */
        link->broker = 0U;
    } else {
        /* nothing started, or Stop: main closes what is open */
    }
    return (status == BENTO_E_CANCELLED) ? status : BENTO_OK;
}

/* mqtt.is_connected(): an unknown state counts as dropped. */
static bool link_is_up(uint32_t broker)
{
    uint32_t state = BENTO_MQTT_STATE_CLOSED;

    if (bento_mqtt_state(broker, &state) != BENTO_OK) {
        state = BENTO_MQTT_STATE_CLOSED;
    }
    return state == BENTO_MQTT_STATE_CONNECTED;
}

/* The BENTO Emulator's C runtime has no MQTT yet (every bento_mqtt_*
 * call answers BENTO_E_UNSUPPORTED): say so on screen and in the
 * console, in bento-ide's words. */
static bento_status_t show_emulator_gap(bento_ui_t *ui)
{
    static const char gap[] = "MQTT จาก C ยังไม่มีใน BENTO Emulator "
                              "ให้รันบน Dev Kit หรือ Eva Kit";
    /* the Emulator does not wrap a label: explicit breaks, two lines
     * of 348/241 px; the printf keeps the one-line text */
    static const char gap_lines[] =
        "MQTT จาก C ยังไม่มีใน BENTO Emulator\n"
        "ให้รันบน Dev Kit หรือ Eva Kit";
    bento_ui_widget_args_t args;
    bento_ui_id_t label;
    bento_status_t status;

    bento_ui_widget_args_init(&args);
    args.text = gap_lines;
    args.text_len = (uint32_t)strlen(gap_lines);
    args.x = GAP_X;
    args.y = GAP_Y;
    args.w = GAP_W;
    args.color = COL_WARN;
    args.font_px = FONT_THAI;
    status = bento_ui_label_create(ui, &args, &label);
    (void)printf("%s / MQTT from C is not in the BENTO Emulator yet: "
                 "run it on a Dev Kit or Eva Kit.\n",
                 gap);
    if (status == BENTO_OK) {
        present(ui);
    }
    return status;
}

/* The message both pipes carry; only the id differs: pipe 1 uses the
 * name of the board paired with Scene, pipe 2 the real user name. */
static bento_status_t build_body(char *body, uint32_t capacity,
                                 const char *ident, int32_t number)
{
    int32_t soil = 0;
    const bento_status_t status = read_soil(&soil);

    (void)snprintf(body, capacity,
                   "{\"id\": \"%s\", \"n\": %" PRId32
                   ", \"soil\": %" PRId32 "}",
                   ident, number, soil);
    return status;
}

/* A pipe that does not send: show the message it would carry, and why
 * it does not. */
static bento_status_t preview(const pipes_screen_t *screen, int32_t k,
                              const char *ident, const char *reason)
{
    char body[BODY_BYTES];
    const bento_status_t status =
        build_body(body, sizeof(body), ident, 1);

    if (status == BENTO_OK) {
        set_text(screen->ui, screen->pipe[k].wire, body);
        show(screen->ui, screen->pipe[k].line, reason, COL_WARN);
    }
    return status;
}

/* One message: made, shown, and sent when the link is up. A link that
 * is down ends the stage: *problem says so. */
static bento_status_t send_value(const pipes_screen_t *screen, int32_t k,
                                 const pipe_conf_t *conf,
                                 const link_t *link, stage_t *stage,
                                 const char **problem)
{
    char body[BODY_BYTES];
    char text[TEXT_BYTES];
    bento_status_t status;

    stage->made++;
    status = build_body(body, sizeof(body), conf->user, stage->made);
    if (status == BENTO_OK) {
        set_text(screen->ui, screen->pipe[k].wire, body);
    }
    if (status == BENTO_OK) {
        if (!link_is_up(link->broker)) { /* publish raises: link down */
            *problem = "สายหลุด";
        } else if (bento_mqtt_publish(link->broker, conf->topic,
                                      (uint32_t)strlen(conf->topic),
                                      (const uint8_t *)body,
                                      (uint32_t)strlen(body), 0U,
                                      0U) == BENTO_OK) {
            stage->sent++;
            (void)snprintf(text, sizeof(text), "ส่งแล้ว %" PRId32 " ใบ",
                           stage->sent);
            set_text(screen->ui, screen->pipe[k].line, text);
        } else {
            /* the broker took it not: the next one tries again */
        }
        present(screen->ui);
    }
    return status;
}

/* The first message goes at once, then one every SEND_MS. */
static bento_status_t run_round(const pipes_screen_t *screen, int32_t k,
                                const pipe_conf_t *conf,
                                const link_t *link, stage_t *stage,
                                const char **problem)
{
    bento_status_t status = BENTO_OK;

    if (!link_is_up(link->broker)) { /* dropped between rounds */
        *problem = "สายหลุด";
    } else {
        const uint32_t now = bento_time_ticks_ms();
        if ((stage->made == 0) ||
            (bento_time_ticks_diff(now, stage->send_ms) >= SEND_MS)) {
            stage->send_ms = now;
            status = send_value(screen, k, conf, link, stage, problem);
        }
    }
    if ((status == BENTO_OK) && (*problem == NULL)) {
        status = sleep_ms((uint32_t)LOOP_MS);
    }
    return status;
}

/* The same message every SEND_MS for STAGE_MS: "" (NULL) when the time
 * is up, or why it stopped. */
static bento_status_t run_stage(const pipes_screen_t *screen, int32_t k,
                                const pipe_conf_t *conf,
                                const link_t *link, const char **problem)
{
    stage_t stage;
    bento_status_t status = BENTO_OK;

    (void)memset(&stage, 0, sizeof(stage));
    stage.start_ms = bento_time_ticks_ms();
    stage.send_ms = stage.start_ms;
    while ((status == BENTO_OK) && (*problem == NULL) &&
           (bento_time_ticks_diff(bento_time_ticks_ms(),
                                  stage.start_ms) < STAGE_MS)) {
        status = run_round(screen, k, conf, link, &stage, problem);
    }
    return status;
}

/* One pipe at a time: connect, send, close (the .py's mqtt holds one
 * connection at a time; here too the link is always closed). */
static bento_status_t play(const pipes_screen_t *screen, int32_t k,
                           const pipe_conf_t *conf, link_t *link)
{
    const char *problem = NULL;
    bool linked = false;
    bool no_mqtt = false;
    bento_status_t status = open_pipe(conf, link, &linked, &no_mqtt);

    if ((status == BENTO_OK) && no_mqtt && !link->gap_shown) {
        link->gap_shown = true;
        status = show_emulator_gap(screen->ui);
    }
    if ((status == BENTO_OK) && !linked) {
        show(screen->ui, screen->pipe[k].line,
             no_mqtt ? "MQTT จาก C ยังไม่มีใน Emulator" : conf->failed,
             COL_BAD);
        status = beep(screen->ui, TUNE_BAD);
    } else if (status == BENTO_OK) {
        show_link(screen, true);
        show(screen->ui, screen->pipe[k].line, conf->topic, COL_OK);
        status = beep(screen->ui, TUNE_START);
        if (status == BENTO_OK) {
            status = run_stage(screen, k, conf, link, &problem);
        }
        (void)bento_mqtt_close(link->broker); /* frees it, any state */
        link->broker = 0U;
        (void)printf("[MQTT] Disconnected\n");
        show_link(screen, false);
        if ((status == BENTO_OK) && (problem != NULL)) {
            show(screen->ui, screen->pipe[k].line, problem, COL_BAD);
            status = beep(screen->ui, TUNE_BAD);
        }
    } else {
        /* Stop while connecting: main closes what is open */
    }
    return status;
}

/* Why pipe 1 does not send, or NULL: the .py's three checks, then the
 * one the C library adds (no TLS). */
static const char *scene_problem(void)
{
    const char *problem = NULL;

    if (SCENE_IP[0] == '\0') {
        problem = "SCENE_IP ว่าง: ไม่ส่ง";
    } else if ((strcmp(USER1, USER1_UNSET) == 0) ||
               (strcmp(PASS1, PASS1_UNSET) == 0)) {
        problem = "ยังไม่ใส่ USER1 PASS1 จาก Scene: ไม่ส่ง";
    } else if (USE_TLS1) {
        (void)printf("USE_TLS1 is true, but the C library has no TLS "
                     "yet: pair the board in Scene in Plain mode, "
                     "set PORT1 to its plain port and USE_TLS1 = false.\n");
        problem = "C ยังไม่มี TLS: จับคู่ Plain และ USE_TLS1 = false";
    } else {
        /* nothing wrong: pipe 1 may connect */
    }
    return problem;
}

/* Why pipe 2 does not send, or NULL: the account still has its
 * placeholders, so nothing goes out at all. */
static const char *account_problem(void)
{
    const char *problem = NULL;

    if ((strcmp(USERNAME, USER_UNSET) == 0) ||
        (strcmp(PASSWORD, PASS_UNSET) == 0)) {
        problem = "แก้ USERNAME กับ PASSWORD ก่อน";
    }
    return problem;
}

/* One pipe: the message it would carry when it does not send, else
 * the connect, the sending and the close. */
static bento_status_t run_pipe(const pipes_screen_t *screen, int32_t k,
                               const pipe_conf_t *conf, link_t *link,
                               const char *problem)
{
    return (problem != NULL) ? preview(screen, k, conf->user, problem)
                             : play(screen, k, conf, link);
}

/* WiFi when it is set (NULL = joined, else the reason), then pipe 1
 * (open envelope), then pipe 2. */
static bento_status_t run_program(const pipes_screen_t *screen,
                                  link_t *link)
{
    const pipe_conf_t scene = {SCENE_IP, CLIENT_ID1, USER1, PASS1, TOPIC1,
                               "ต่อ Scene ไม่ได้หรือไม่รับ ตรวจ SCENE_IP USER1 PASS1",
                               PORT1};
    const pipe_conf_t sealed = {BROKER, link->client_id, USERNAME,
                                PASSWORD, link->topic,
                                "ต่อ broker ไม่ได้หรือปฏิเสธ ตรวจเน็ต พอร์ต และบัญชี",
                                PORT};
    const char *wifi_problem = "ยังไม่ตั้ง WiFi: ไม่ส่ง";
    bool joined = false;
    bento_status_t status = BENTO_OK;

    if (WIFI_SSID[0] != '<') {
        /* the label is up before the line that blocks */
        show(screen->ui, screen->note, "ต่อ WiFi... จอนิ่งได้", COL_WARN);
        status = connect_wifi(&joined);
        wifi_problem = joined ? NULL : "ต่อ WiFi ไม่ได้";
    }
    if (status == BENTO_OK) {
        const char *first = (wifi_problem != NULL) ? wifi_problem
                                                   : scene_problem();
        const char *second = (wifi_problem != NULL) ? wifi_problem
                                                    : account_problem();

        status = run_pipe(screen, 0, &scene, link, first);
        if (status == BENTO_OK) {
            status = run_pipe(screen, 1, &sealed, link, second);
        }
    }
    return status;
}

int main(void)
{
    pipes_screen_t screen;
    link_t link;
    bento_status_t status;

    (void)memset(&screen, 0, sizeof(screen));
    (void)memset(&link, 0, sizeof(link));
    screen.ui = bento_runtime_get_ui();
    build_client_id(link.client_id);
    (void)snprintf(link.topic, sizeof(link.topic),
                   "bento/%s/core/pipes", USERNAME);
    /* a board without ui.volume answers BENTO_E_UNSUPPORTED and is
     * skipped as the .py skips it; elsewhere it waits for no answer */
    (void)bento_ui_sfx_volume_set(screen.ui, SPEAKER);
    status = build_screen(&screen);
    if (status == BENTO_OK) {
        status = run_program(&screen, &link);
    }
    if (link.broker != 0U) { /* a Stop while connecting or sending */
        (void)bento_mqtt_close(link.broker); /* frees it, any state */
    }
    if (status == BENTO_OK) {
        show(screen.ui, screen.note,
             "จบรอบแล้ว - กด Program to Device อีกครั้งเพื่อเล่นใหม่",
             COL_WARN);
        status = beep(screen.ui, TUNE_GOOD);
    }
    return (status == BENTO_E_CANCELLED) ? 0 : (int)status;
}
