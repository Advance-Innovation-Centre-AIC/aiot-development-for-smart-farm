/*
 * idea_13_fertilizer_store.c -- โกดังปุ๋ย: ความชื้นสูง ปุ๋ยจับก้อน
 * มือถือรู้ทันที (Fertiliser store: damp air cakes the fertiliser, the
 * phone knows at once)
 *
 * ไฟล์นี้เป็นจุดเริ่มต้นของโครงงาน แม่แบบ A (idea_3_silo) โครงเน็ตเดิม
 * หน้าจอใหม่: กระสอบปุ๋ย 3 ใบ (Bar ตั้ง) เทียบเกณฑ์ของแต่ละชนิด และกราฟ
 * บอร์ดคิดเอง 2 อย่าง: แต้มจับก้อนสะสม (%RH ที่เกิน x นาที) และนับครั้ง
 * ที่ความชื้นพุ่ง (ประตูเปิด) ส่ง MQTT หัวข้อและคีย์เหมือน sf2_04 +
 * "cake_pts" และ "spikes" (ครั้งที่ RH พุ่ง 5 % ใน 10 วินาที) คำสั่ง ack
 * และ set t_hi เหมือนเดิม ลองเล่น: เป่าลมหายใจใส่บอร์ด จนขึ้นเตือน แล้ว
 * ส่ง {"cmd":"ack"} หรือกด SW5 ต้องแก้ก่อนรัน: WIFI_SSID, WIFI_PASS,
 * USERNAME, PASSWORD, CROP, TEMP_OFFSET เกณฑ์ = ค่าสาธิตในห้องเรียน
 * ไม่ใช่คำแนะนำทางเกษตร
 * บัญชี broker ห้องเรียน: ชื่อผู้ใช้ดูที่ /me รหัสผ่านใช้รหัสบนบัตร
 * ถ้าไม่ได้รับบัตร บัตรหาย หรือลืม ให้กด ขอรหัสผ่าน MQTT ใหม่ ที่ /me
 * (ได้รหัสใหม่ แสดงครั้งเดียว รหัสเดิมใช้ไม่ได้ทันที) ภาษา C ยังไม่มี
 * TLS จึงใช้พอร์ต 1884 ไม่เข้ารหัสทางสาย (.py ใช้ 8886 กับ TLS)
 * ห้ามส่งของลับ
 *
 * A project starter on template A (idea_3_silo): the same network
 * code, a new screen. Three fertiliser sacks (upright Bars), each
 * against its own limit, and a chart. The board works out caking
 * points (RH over the limit times minutes) and counts humidity
 * spikes (a door opened), and sends the sf2_04 topic and keys plus
 * "cake_pts" and "spikes" (RH up 5 % within 10 seconds); the
 * commands are still ack and set t_hi. Try it: breathe on the board
 * until the alert shows, then send {"cmd":"ack"} or press SW5. Edit
 * WIFI_SSID, WIFI_PASS, USERNAME, PASSWORD, CROP and TEMP_OFFSET
 * first. The limits are classroom values, not farming advice.
 * The class broker needs an account: the user name is on /me and the
 * password is the one on the card (no card, lost or forgotten: press
 * the button for a new MQTT password on /me; the new password shows
 * once and the old one stops working at once). C has no TLS yet, so
 * the port is 1884, plain on the wire: send nothing secret.
 *
 * Twin of idea_13_fertilizer_store.py
 * (aiot-development-for-smart-farm/project/idea_13_fertilizer_store.py).
 * Style: CLEAN_C.md.

 * Differs from the original:
 *   - json.loads: a small reader takes "cmd" and "t_hi" from one
 *     top-level object, skipping nested values by their brackets.
 *     Text that is not one object changes nothing, as the except
 *     does; so does text only MicroPython's lenient reader takes
 *     (a missing comma or colon).
 *   - "cmd" is compared as written: a backslash escape in it is
 *     not decoded, and the payload is not checked for UTF-8.
 *   - json.dumps: the same keys and values, written in the order the
 *     .py lists them (MicroPython's dict prints its hash-slot order).
 *   - get_message() keeps one slot a newer message overwrites; the C
 *     client keeps a ring, so each round takes every waiting message
 *     and keeps the newest.
 *   - Prints: the [WiFi] and [MQTT] lines C can know; the binding's
 *     lines with radio or cy result codes are not printed.
 *   - The Stop exception is a halted flag that ends every loop; the
 *     finally is the client close and "[MQTT] Disconnected" in main.
 *   - The IDE's Stop ends the program quietly, where MicroPython
 *     raises KeyboardInterrupt.
 *   - import pots, buttons and rgbmatrix fail before anything is
 *     drawn on a board without the QWA309 base board; here the first
 *     such call ends the program with its status.
 *   - hasattr(ui, "volume"): the volume is set; a board without it
 *     answers E_UNSUPPORTED, which is skipped like the hasattr.
 *   - SACK_TRACK (sack track colours) is defined in the .py but never
 *     used, so it has no twin here.
 *   - In the BENTO Emulator, MQTT from C is not available yet: the
 *     program says so and ends.
 *   - mqtt.connect(): C has no TLS, so PORT is 1884 and USE_TLS is
 *     false, where the .py uses 8886 with TLS. With USE_TLS true the
 *     program stops with a message (the library would answer
 *     BENTO_E_UNSUPPORTED).
 *   - CLIENT_ID is cut to the 23 bytes the library takes (the .py
 *     cuts at 31): the user name part is cut to 18 bytes so the
 *     "-fert" ending stays.
 *   - One connect try, as in the .py: a broker that answers
 *     BENTO_E_PERMISSION or BENTO_E_FAILED is the .py's False (the
 *     user name or the password); no answer at all is its None.
 *   - USERNAME and PASSWORD are checked against the library's size
 *     limits (BENTO_MQTT_USER_MAX, BENTO_MQTT_PASS_MAX), which the
 *     .py leaves to the broker.
 */
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "bento_buttons.h"
#include "bento_fmt.h"
#include "bento_mqtt.h"
#include "bento_pots.h"
#include "bento_rgbmatrix.h"
#include "bento_runtime.h"
#include "bento_sensors.h"
#include "bento_time.h"
#include "bento_ui_core.h"
#include "bento_wifi.h"

/* ---- แก้ก่อนรัน: settings (MISRA deviation CT02) ---- */
static const char WIFI_SSID[] = "<ชื่อ Hotspot ของกลุ่ม>";
static const char WIFI_PASS[] = "<รหัส Hotspot ของกลุ่ม>";
/* จากหน้า broker.bentoedge.com/me (พิมพ์เล็กทั้งหมด) */
static const char USERNAME[] = "<ชื่อผู้ใช้>";
/* รหัสบนบัตร (ไม่ได้บัตร กดขอรหัสใหม่ที่ /me) ห้ามเก็บรหัสจริงลงไฟล์
 * ก่อนส่งงานแก้กลับ */
static const char PASSWORD[] = "<รหัสผ่านบนบัตร>";
/* ค่าเดิมที่ยังไม่แก้ (ใช้เช็ก) */
static const char USER_UNSET[] = "<ชื่อผู้ใช้>";
static const char PASS_UNSET[] = "<รหัสผ่านบนบัตร>";
static const char CROP[] = "ปุ๋ยยูเรีย";
/* บอร์ดอ่านสูงกว่าห้อง: ใส่ค่าชดเชย เช่น -7.0 */
static const bento_real_t TEMP_OFFSET = (bento_real_t)0.0;

/* BENTO Edge Broker ของหลักสูตร ไม่ต้องแก้ */
static const char BROKER[] = "broker.bentoedge.com";
/* C ยังไม่มี TLS: พอร์ต 1884 ไม่เข้ารหัสทางสาย (.py ใช้ 8886 กับ TLS)
 * C has no TLS yet: port 1884, plain, with the account */
static const uint16_t PORT = 1884U;
/* true = ขอ TLS: โปรแกรมหยุดพร้อมข้อความ (ไลบรารีตอบ
 * BENTO_E_UNSUPPORTED) */
static const bool USE_TLS = false;
/* CLIENT_ID = USERNAME cut to 18 bytes + "-fert", in open_broker() */
/* TOPIC_EVENT = "bento/" + USERNAME + "/event", built in main() */
/* TOPIC_CMD = "bento/" + USERNAME + "/cmd", built in main() */
/* ---- end of settings ---- */

enum { /* timing, in ms */
    READ_MS = 1000,
    BEEP_MS = 5000,
    POLL_MS = 20,
    RUN_MS = 600000,
    SETTLE_MS = 200, /* the cleared screen settles */
    NOTE_MS = 90,
    NOTE_GAP_MS = 100,
    CONNECT_POLL_MS = 100,
    MS_PER_S = 1000,
    SCROLL_MS = 80
};
enum { /* the broker */
    KEEPALIVE_S = 60,
    CLIENT_NAME_MAX = 18 /* 23 less "-fert" */
};
enum { /* the farm */
    T_HI_MAX = 45,
    FAR_C = 3,   /* this far past a limit is level 2 */
    FAR_RH = 10, /* the same for humidity */
    SUN_POT = 2, /* VR3 */
    SUN_MAX_C = 10,
    POT_FULL = 4095,
    CONFIRM_BUTTON = 1, /* SW5 */
    RH_FULL = 100,
    SACK_MAX = 130, /* a sack bar: 100 = as damp as its own limit */
    SACK_FAR_RH = 10,
    SPIKE_RH = 5,       /* this much rise ... */
    SPIKE_S = 10,       /* ... within this many readings is a spike */
    SPIKE_CLEAR_RH = 2, /* below this rise the spike is over */
    CHART_POINTS = 400,
    S_PER_MIN = 60,
    CROP_COUNT = 3,
    INT_CAP = 1000000, /* any larger JSON integer is out of range */
    DECIMAL_BASE = 10
};
enum { /* sound */
    SPEAKER = 40,
    VOLUME = 25
};
enum { /* alert levels */
    LEVEL_NONE = -1,
    LEVEL_OK = 0,
    LEVEL_WARN = 1,
    LEVEL_BAD = 2,
    LEVEL_COUNT = 3
};
enum { /* one crop's limits, in this order */
    LIM_T_LO,
    LIM_T_HI,
    LIM_H_LO,
    LIM_H_HI,
    LIM_COUNT
};
enum { /* โกดังปุ๋ย: เทาเข้ม เหลืองเตือนภัย, 0xRRGGBB */
    COL_TEXT = 0xECEFF4,
    COL_DIM = 0x8E96A3,
    COL_CARD = 0x1C1F24,
    COL_EDGE = 0xFFC300,
    COL_OK = 0x3DBE8B,
    COL_WARN = 0xFF9F1C,
    COL_BAD = 0xF0433A,
    COL_HAZ = 0xFFC300,
    CARD_TITLE_COLOR = COL_HAZ
};
enum { /* layout, in px */
    AUTO_PX = -1,
    BOX_X = 212,
    BOX_Y = 90,
    BOX_W = 368,
    BOX_H = 150,
    CARD_RADIUS = 4,
    CARD_BORDER = 1,
    SACK_X = 22,
    SACK_STEP_PX = 166,
    DOT_DX = 27,
    DOT_Y = 72,
    DOT_PX = 16,
    DOT_RADIUS = 8,
    SACK_Y = 90,
    SACK_W = 70,
    SACK_H = 140,
    SACK_NAME_Y = 236,
    SACK_NAME_PX = 20,
    SACK_PERCENT_Y = 262,
    SACK_PERCENT_PX = 20,
    CARD_TITLE_DX = 10,
    CARD_TITLE_DY = 6,
    TITLE_PX = 20
};
enum {                      /* buffers, in bytes */
    TEXT_BYTES = 128,       /* a SET_TEXT carries at most 126 */
    WHY_THAI_BYTES = 64,    /* two Thai problems and " + " */
    WHY_ENGLISH_BYTES = 16, /* "cold+dry" */
    TOPIC_BYTES = 80, /* "bento/", a 64-byte user name, "/event" */
    CLIENT_ID_BYTES = 24, /* 23 at most, the library's limit */
    PAYLOAD_BYTES = 320, /* 256 and a 64-byte user name */
    TOPIC_KEEP = 128,  /* the binding keeps 127 bytes */
    PAYLOAD_KEEP = 255 /* and 255 of the payload */
};

/* The kept widgets, in the order build_screen() makes them. */
enum {
    SLOT_DOT, /* three of each, one per sack */
    SLOT_DOT_2ND,
    SLOT_DOT_3RD,
    SLOT_SACK,
    SLOT_SACK_2ND,
    SLOT_SACK_3RD,
    SLOT_PERCENT,
    SLOT_PERCENT_2ND,
    SLOT_PERCENT_3RD,
    SLOT_CHART,
    SLOT_SEG,
    SLOT_TEMP,
    SLOT_SUN,
    SLOT_MOOD,
    SLOT_CAKE,
    SLOT_SPIKE,
    SLOT_REPLY,
    SLOT_STATUS,
    SLOT_MQ,
    SLOT_MQ_TEXT,
    SLOT_COUNT
};
enum { /* a widget the program never changes */
    SLOT_NONE = SLOT_COUNT
};
enum { /* the kinds of widget on this screen */
    KIND_LABEL,
    KIND_CARD, /* a Panel and its title */
    KIND_PANEL,
    KIND_SEG7,
    KIND_BAR,
    KIND_LED,
    KIND_CHART
};
enum { /* tunes */
    TUNE_TAP,
    TUNE_GOOD,
    TUNE_BAD,
    TUNE_EMPTY,
    TUNE_COUNT
};
enum { /* the longest tune */
    TUNE_NOTES_MAX = 3
};
enum { /* the Emulator notice: two lines of 20 px wrap in GAP_W */
    GAP_X = 20,
    GAP_Y = 299,
    GAP_W = 490,
    GAP_H = 52,
    GAP_PX = 20
};
enum { /* JSON values */
    VALUE_STRING,
    VALUE_NUMBER,
    VALUE_TRUE,
    VALUE_FALSE,
    VALUE_NULL,
    VALUE_NESTED
};

typedef struct {
    uint8_t kind;
    uint8_t slot;
    const char *text;
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
    uint32_t color;
    int32_t min;
    int32_t max;
    int32_t value; /* value=: a font size or a start value */
} widget_spec_t;

typedef struct {
    const char *thai;
    const char *code;
    int32_t limits[LIM_COUNT];
} crop_t;

typedef struct {
    uint8_t count;
    uint8_t notes[TUNE_NOTES_MAX];
} tune_t;

typedef struct {
    bento_ui_t *ui;
    bento_ui_id_t ids[SLOT_COUNT];
    uint8_t limit_series; /* the chart's red limit line */

    bento_ui_id_t box;
    bool has_box;
} screen_t;

/* What the .py keeps in its Watch object. */
typedef struct {
    const crop_t *crop;
    int32_t lim[LIM_COUNT];
    int32_t level;
    bool acked;
    int32_t alerts;
    bool has_reading;  /* false: read again in the next round */
    bento_real_t cake; /* the sum of (RH - limit) / 60, every second */
    int32_t spikes;
    bento_real_t history[SPIKE_S]; /* RH of the last SPIKE_S readings */
    uint32_t history_len;
    bool in_spike;
} watch_t;

typedef struct {
    screen_t screen;
    watch_t watch;
    uint32_t broker;   /* 0 = no client */
    bool halted;       /* the .py raised Stop */
    bool emulator_gap; /* the BENTO Emulator has no MQTT from C */
    bool refused;      /* the broker said no: the login */
    char topic_event[TOPIC_BYTES];
    char topic_cmd[TOPIC_BYTES];
} farm_t;

typedef struct {
    bento_real_t temp_c; /* with the offset and the sun */
    bento_real_t rh;
    int32_t sun_c;
} reading_t;

typedef struct {
    int32_t level;
    char why_thai[WHY_THAI_BYTES];
    char why_english[WHY_ENGLISH_BYTES];
} verdict_t;

typedef struct {
    uint32_t read_ms;
    uint32_t beep_ms;
    bool was_down;
} timers_t;

typedef struct {
    uint8_t payload[PAYLOAD_KEEP];
    uint32_t len;
} message_t;

typedef struct {
    const uint8_t *text;
    uint32_t len;
    uint32_t at;
} json_reader_t;

typedef struct {
    uint8_t kind;
    uint32_t start;
    uint32_t len;
} json_value_t;

typedef struct {
    bool has_cmd;
    json_value_t cmd;
    bool has_t_hi;
    json_value_t t_hi;
} command_t;

/* (ชื่อไทย, รหัสอังกฤษ, T ต่ำ, T สูง, RH ต่ำ, RH สูง) ค่าสาธิต: ห้อง
 * 60 % = ปกติ เป่าลมหายใจ = เริ่มชื้น เกิน RH สูง + 10 = จับก้อน.
 * Every sack on the screen reads its own row. */
static const crop_t CROPS[CROP_COUNT] = {
    {"ปุ๋ยยูเรีย", "urea", {15, 38, 0, 65}},
    {"ปุ๋ยสูตรผสม", "npk", {15, 38, 0, 70}},
    {"ปุ๋ยอินทรีย์", "organic", {15, 38, 0, 75}}};

/* ---- small helpers ---- */

/* Sleeps, and turns Stop into BENTO_E_CANCELLED. */
static bento_status_t wait_ms(uint32_t duration_ms)
{
    bento_status_t status = bento_time_sleep_ms(duration_ms);

    if ((status == BENTO_OK) && !bento_runtime_is_running()) {
        status = BENTO_E_CANCELLED;
    }
    return status;
}

static bool going_on(bento_status_t status, const farm_t *farm)
{
    return (status == BENTO_OK) && !farm->halted;
}

/* The widget setters ignore a refusal, as modui.c does. */
static void set_text(const screen_t *screen, uint32_t slot,
                     const char *text)
{
    (void)bento_ui_set_text(screen->ui, screen->ids[slot], text,
                            (uint32_t)strlen(text));
}

static void set_color(const screen_t *screen, uint32_t slot,
                      uint32_t color)
{
    (void)bento_ui_set_color(screen->ui, screen->ids[slot], color);
}

static void set_value(const screen_t *screen, uint32_t slot,
                      int32_t value)
{
    (void)bento_ui_set_value(screen->ui, screen->ids[slot], value);
}

/* ui.poll() here only lets the screen catch up; it answers no
 * events when it fails. */
static void drain_events(const screen_t *screen)
{
    bento_ui_event_t events[BENTO_UI_POLL_EVENTS_MAX];
    uint32_t count = 0U;

    (void)bento_ui_poll(screen->ui, events, BENTO_UI_POLL_EVENTS_MAX,
                        &count, NULL);
}

static bento_status_t beep(bento_ui_t *ui, uint32_t tune)
{
    static const tune_t tunes[TUNE_COUNT] = {{1U, {76U, 0U, 0U}},
                                             {3U, {72U, 79U, 84U}},
                                             {2U, {84U, 76U, 0U}},
                                             {3U, {84U, 76U, 69U}}};
    bento_status_t status = BENTO_OK;
    uint32_t i;

    for (i = 0U; (status == BENTO_OK) && (i < tunes[tune].count); i++) {
        /* ui.tone() sends and forgets (modui.c) */
        (void)bento_ui_sfx_tone(ui, tunes[tune].notes[i],
                                (uint8_t)BENTO_UI_WAVE_SINE,
                                (uint8_t)VOLUME, (uint16_t)NOTE_MS);
        status = wait_ms(NOTE_GAP_MS);
    }
    return status;
}

/* round(value, 1): nearbyint(value * 10) / 10 in the board's float
 * width (py/modbuiltins.c), a tie going to the even one. */
static bento_real_t round_tenths(bento_real_t value)
{
    const bento_real_t scale = (bento_real_t)10.0;
    const bento_real_t half = (bento_real_t)0.5;
    const bento_real_t scaled = value * scale;
    int32_t whole = (int32_t)scaled; /* toward zero */
    const bento_real_t rest = scaled - (bento_real_t)whole;
    const bool odd = (whole % 2) != 0;

    if ((rest > half) || ((rest == half) && odd)) {
        whole++;
    } else if ((rest < -half) || ((rest == -half) && odd)) {
        whole--;
    } else {
        /* already the nearest */
    }
    return (bento_real_t)whole / scale;
}

/* ---- 2) ฮาร์ดแวร์ ---- */

/* false when the sensor cannot be read, as the except does. */
static bool read_climate(reading_t *reading)
{
    float temp_c = 0.0F;
    float rh = 0.0F;
    bool ok = bento_sensors_sht40_temperature(&temp_c) == BENTO_OK;

    ok = ok && (bento_sensors_sht40_humidity(&rh) == BENTO_OK);
    if (ok) {
        reading->temp_c = (bento_real_t)temp_c + TEMP_OFFSET;
        reading->rh = (bento_real_t)rh;
    }
    return ok;
}

/* ---- 3) สมอง ---- */

/* The settings, checked once before anything connects: the first
 * problem as a text for the screen, or NULL. This library has no TLS
 * yet; the lengths are the library's limits for the login. */
static const char *settings_problem(void)
{
    const char *problem = NULL;

    if (USE_TLS) {
        problem = "C ยังไม่มี TLS: ตั้ง PORT = 1884 กับ USE_TLS = false";
    } else if ((strcmp(USERNAME, USER_UNSET) == 0) ||
               (strcmp(PASSWORD, PASS_UNSET) == 0)) {
        problem = "แก้ USERNAME กับ PASSWORD ก่อน";
    } else if ((strlen(USERNAME) > (size_t)BENTO_MQTT_USER_MAX) ||
               (strlen(PASSWORD) > (size_t)BENTO_MQTT_PASS_MAX)) {
        problem = "USERNAME หรือ PASSWORD ยาวเกินที่ broker รับ";
    } else {
        /* the settings are fine */
    }
    return problem;
}

/* The index of CROP in CROPS, or -1 when it is none of them. */
static int32_t find_crop(void)
{
    int32_t found = -1;
    int32_t i;

    for (i = 0; (found < 0) && (i < CROP_COUNT); i++) {
        if (strcmp(CROPS[i].thai, CROP) == 0) {
            found = i;
        }
    }
    return found;
}

/* Adds a piece to the end of text, never past its size. */
static void put_text(char *text, size_t size, size_t *used,
                     const char *piece)
{
    size_t i;

    for (i = 0U; (piece[i] != '\0') && ((*used + 1U) < size); i++) {
        text[*used] = piece[i];
        (*used)++;
    }
    text[*used] = '\0';
}

static void append(char *text, size_t size, const char *separator,
                   const char *part)
{
    size_t used = strlen(text);

    if (used > 0U) {
        put_text(text, size, &used, separator);
    }
    put_text(text, size, &used, part);
}

/* The level 0-2 and the problems in Thai and English; level 2 is
 * far out (FAR_C past a temperature limit or FAR_RH past RH). */
static void judge(const reading_t *reading, const int32_t *lim,
                  verdict_t *verdict)
{
    static const char *const thai[LIM_COUNT] = {"หนาวไป", "ร้อนไป",
                                                "แห้งไป", "ชื้นเกิน"};
    static const char *const english[LIM_COUNT] = {"cold", "hot", "dry",
                                                   "wet"};
    const bento_real_t temp_c = reading->temp_c;
    const bento_real_t rh = reading->rh;
    bool out[LIM_COUNT];
    bool far;
    uint32_t i;

    out[LIM_T_LO] = temp_c < (bento_real_t)lim[LIM_T_LO];
    out[LIM_T_HI] = temp_c > (bento_real_t)lim[LIM_T_HI];
    out[LIM_H_LO] = rh < (bento_real_t)lim[LIM_H_LO];
    out[LIM_H_HI] = rh > (bento_real_t)lim[LIM_H_HI];
    far = (temp_c < (bento_real_t)(lim[LIM_T_LO] - FAR_C)) ||
          (temp_c > (bento_real_t)(lim[LIM_T_HI] + FAR_C)) ||
          (rh < (bento_real_t)(lim[LIM_H_LO] - FAR_RH)) ||
          (rh > (bento_real_t)(lim[LIM_H_HI] + FAR_RH));
    verdict->why_thai[0] = '\0';
    verdict->why_english[0] = '\0';
    for (i = 0U; i < (uint32_t)LIM_COUNT; i++) {
        if (out[i]) {
            append(verdict->why_thai, sizeof(verdict->why_thai), " + ",
                   thai[i]);
            append(verdict->why_english, sizeof(verdict->why_english),
                   "+", english[i]);
        }
    }
    if (verdict->why_english[0] == '\0') {
        verdict->level = LEVEL_OK;
        (void)snprintf(verdict->why_thai, sizeof(verdict->why_thai),
                       "แห้งดี");
        (void)snprintf(verdict->why_english,
                       sizeof(verdict->why_english), "ok");
    } else {
        verdict->level = far ? LEVEL_BAD : LEVEL_WARN;
    }
}

/* ---- JSON: the two fields on_command() asks for ---- */

static bool at_end(const json_reader_t *reader)
{
    return reader->at >= reader->len;
}

static uint8_t peek(const json_reader_t *reader)
{
    return at_end(reader) ? 0U : reader->text[reader->at];
}

static bool is_space(uint8_t byte)
{
    return (byte == (uint8_t)' ') || (byte == (uint8_t)'\t') ||
           (byte == (uint8_t)'\n') || (byte == (uint8_t)'\r');
}

static bool is_digit(uint8_t byte)
{
    return (byte >= (uint8_t)'0') && (byte <= (uint8_t)'9');
}

static bool is_token_byte(uint8_t byte)
{
    return is_digit(byte) ||
           ((byte >= (uint8_t)'a') && (byte <= (uint8_t)'z')) ||
           (byte == (uint8_t)'E') || (byte == (uint8_t)'.') ||
           (byte == (uint8_t)'+') || (byte == (uint8_t)'-');
}

static void skip_space(json_reader_t *reader)
{
    while (!at_end(reader) && is_space(peek(reader))) {
        reader->at++;
    }
}

/* Takes byte after any spaces; false when something else is there. */
static bool take_byte(json_reader_t *reader, uint8_t byte)
{
    bool taken;

    skip_space(reader);
    taken = !at_end(reader) && (peek(reader) == byte);
    if (taken) {
        reader->at++;
    }
    return taken;
}

/* A string from its opening quote; value holds what is inside. */
static bool read_string(json_reader_t *reader, json_value_t *value)
{
    bool closed = false;

    reader->at++;
    value->kind = VALUE_STRING;
    value->start = reader->at;
    while (!closed && !at_end(reader)) {
        const uint8_t byte = peek(reader);

        if (byte == (uint8_t)'\\') {
            reader->at += 2U; /* the escaped byte is never the end */
        } else {
            closed = byte == (uint8_t)'"';
            reader->at++;
        }
    }
    value->len = closed ? ((reader->at - value->start) - 1U) : 0U;
    return closed;
}

/* One bracket byte: a { or [ goes one level in, a } or ] one out
 * (either closes either kind, as MicroPython's reader allows). */
static void step_bracket(uint8_t byte, uint32_t *depth, bool *done)
{
    if ((byte == (uint8_t)'{') || (byte == (uint8_t)'[')) {
        (*depth)++;
    } else if ((byte == (uint8_t)'}') || (byte == (uint8_t)']')) {
        (*depth)--;
        *done = *depth == 0U;
    } else {
        /* a byte inside the nested value */
    }
}

/* A list or object inside the command: skipped by its brackets. */
static bool skip_nested(json_reader_t *reader, json_value_t *value)
{
    json_value_t inner;
    uint32_t depth = 0U;
    bool ok = true;
    bool done = false;

    value->kind = VALUE_NESTED;
    while (ok && !done) {
        if (at_end(reader)) {
            ok = false;
        } else if (peek(reader) == (uint8_t)'"') {
            ok = read_string(reader, &inner);
        } else {
            step_bracket(peek(reader), &depth, &done);
            reader->at++;
        }
    }
    return ok;
}

/* The len bytes at text are exactly word (text needs no NUL). */
static bool bytes_are(const uint8_t *text, uint32_t len,
                      const char *word)
{
    bool same = len == (uint32_t)strlen(word);
    uint32_t i;

    for (i = 0U; same && (i < len); i++) {
        same = text[i] == (uint8_t)word[i];
    }
    return same;
}

static bool is_word(const json_reader_t *reader,
                    const json_value_t *value, const char *word)
{
    return bytes_are(&reader->text[value->start], value->len, word);
}

/* Moves past digits; false when there is none. */
static bool skip_digits(const uint8_t *text, uint32_t len, uint32_t *at)
{
    const uint32_t first = *at;

    while ((*at < len) && is_digit(text[*at])) {
        (*at)++;
    }
    return *at > first;
}

/* -?digits(.digits)?([eE][+-]?digits)? and nothing else. */
static bool is_number(const json_reader_t *reader,
                      const json_value_t *value)
{
    const uint8_t *text = &reader->text[value->start];
    const uint32_t len = value->len;
    uint32_t at = ((len > 0U) && (text[0] == (uint8_t)'-')) ? 1U : 0U;
    bool ok = skip_digits(text, len, &at);

    if (ok && (at < len) && (text[at] == (uint8_t)'.')) {
        at++;
        ok = skip_digits(text, len, &at);
    }
    if (ok && (at < len) &&
        ((text[at] == (uint8_t)'e') || (text[at] == (uint8_t)'E'))) {
        at++;
        if ((at < len) && ((text[at] == (uint8_t)'+') ||
                           (text[at] == (uint8_t)'-'))) {
            at++;
        }
        ok = skip_digits(text, len, &at);
    }
    return ok && (at == len);
}

/* A number, true, false or null. */
static bool read_token(json_reader_t *reader, json_value_t *value)
{
    bool ok = true;

    value->start = reader->at;
    while (!at_end(reader) && is_token_byte(peek(reader))) {
        reader->at++;
    }
    value->len = reader->at - value->start;
    if (is_word(reader, value, "true")) {
        value->kind = VALUE_TRUE;
    } else if (is_word(reader, value, "false")) {
        value->kind = VALUE_FALSE;
    } else if (is_word(reader, value, "null")) {
        value->kind = VALUE_NULL;
    } else {
        value->kind = VALUE_NUMBER;
        ok = is_number(reader, value);
    }
    return ok;
}

static bool read_value(json_reader_t *reader, json_value_t *value)
{
    bool ok;

    skip_space(reader);
    if (peek(reader) == (uint8_t)'"') {
        ok = read_string(reader, value);
    } else if ((peek(reader) == (uint8_t)'{') ||
               (peek(reader) == (uint8_t)'[')) {
        ok = skip_nested(reader, value);
    } else {
        ok = read_token(reader, value);
    }
    return ok;
}

/* "key": value; a later "cmd" or "t_hi" wins, as in a dict. */
static bool read_member(json_reader_t *reader, command_t *command)
{
    json_value_t key;
    json_value_t value;
    bool ok;

    skip_space(reader);
    ok = (peek(reader) == (uint8_t)'"') && read_string(reader, &key);
    ok = ok && take_byte(reader, (uint8_t)':');
    ok = ok && read_value(reader, &value);
    if (ok && is_word(reader, &key, "cmd")) {
        command->cmd = value;
        command->has_cmd = true;
    } else if (ok && is_word(reader, &key, "t_hi")) {
        command->t_hi = value;
        command->has_t_hi = true;
    } else {
        /* a key the program does not ask for */
    }
    return ok;
}

/* json.loads of one object: false when the text is anything else. */
static bool read_command(const message_t *message, command_t *command)
{
    json_reader_t reader = {message->payload, message->len, 0U};
    bool ok = take_byte(&reader, (uint8_t)'{');
    bool closed = ok && take_byte(&reader, (uint8_t)'}');

    (void)memset(command, 0, sizeof(*command));
    while (ok && !closed) {
        ok = read_member(&reader, command);
        closed = ok && take_byte(&reader, (uint8_t)'}');
        if (ok && !closed) {
            ok = take_byte(&reader, (uint8_t)',');
        }
    }
    skip_space(&reader);
    return ok && at_end(&reader);
}

/* isinstance(v, int): an integer, or true and false (bool is an
 * int); one past INT_CAP stands for any larger value. */
static bool value_as_int(const message_t *message,
                         const json_value_t *value, int32_t *number)
{
    const uint8_t *text = &message->payload[value->start];
    const bool negative =
        (value->len > 0U) && (text[0] == (uint8_t)'-');
    bool is_int = value->kind == VALUE_NUMBER;
    int32_t magnitude = 0;
    uint32_t i;

    for (i = negative ? 1U : 0U; is_int && (i < value->len); i++) {
        is_int = is_digit(text[i]);
        if (is_int && (magnitude <= INT_CAP)) {
            magnitude = (magnitude * DECIMAL_BASE) + (int32_t)text[i] -
                        (int32_t)'0';
        }
    }
    *number = negative ? -magnitude : magnitude;
    if (value->kind == VALUE_TRUE) {
        is_int = true;
        *number = 1;
    } else if (value->kind == VALUE_FALSE) {
        is_int = true;
        *number = 0;
    } else {
        /* a number, or no integer at all */
    }
    return is_int;
}

static bool cmd_is(const message_t *message, const command_t *command,
                   const char *word)
{
    const json_value_t *cmd = &command->cmd;

    return command->has_cmd && (cmd->kind == VALUE_STRING) &&
           bytes_are(&message->payload[cmd->start], cmd->len, word);
}

/* ---- 4) เครือข่าย ---- */

/* wifi.connect(): *joined is its True or False. A refused or
 * timed-out join is False; any other failure ends the program, as
 * the binding's OSError does. */
static bento_status_t join_wifi(bool *joined)
{
    bento_wifi_connect_params_t params;
    bento_status_t status;

    bento_wifi_connect_params_init(&params);
    params.ssid = WIFI_SSID;
    params.ssid_len = (uint32_t)strlen(WIFI_SSID);
    params.pass = WIFI_PASS;
    params.pass_len = (uint32_t)strlen(WIFI_PASS);
    params.flags = BENTO_WIFI_F_SAVE_CREDS; /* the binding saves too */
    (void)printf("[WiFi] Connecting...\r\n");
    status = bento_wifi_connect_start(&params);
    if (status == BENTO_OK) {
        status = BENTO_E_IN_PROGRESS;
    }
    while (status == BENTO_E_IN_PROGRESS) {
        status = wait_ms(CONNECT_POLL_MS);
        if (status == BENTO_OK) {
            status = bento_wifi_connect_poll();
        } else { /* Stop between two polls: leave the radio alone */
            (void)bento_wifi_connect_cancel(); /* nothing to report */
        }
    }
    *joined = status == BENTO_OK;
    if ((status == BENTO_E_FAILED) || (status == BENTO_E_TIMEOUT)) {
        status = BENTO_OK;
    }
    return status;
}

/* wifi.ip() is "0.0.0.0" until DHCP answers; so is an address that
 * cannot be read. Prints the line wifi.connect() prints. */
static bool has_address(void)
{
    char address[BENTO_WIFI_IPV4_TEXT_MAX];
    uint32_t ip_v4 = 0U;
    uint32_t length = 0U;

    if (bento_wifi_ip(BENTO_WIFI_IF_STA, &ip_v4) != BENTO_OK) {
        ip_v4 = 0U;
    }
    /* a BENTO_WIFI_IPV4_TEXT_MAX buffer holds any address */
    (void)bento_wifi_ipv4_format(ip_v4, address,
                                 (uint32_t)sizeof(address), &length);
    (void)printf("[WiFi] Connected! IP=%s\r\n", address);
    return ip_v4 != 0U;
}

/* One mqtt.connect(): *linked is its True or False, farm->refused says
 * the broker answered no (the login), as against no answer (None). A
 * client that did not link is closed, as the binding does. */
static bento_status_t open_broker(farm_t *farm, bool *linked)
{
    char client_id[CLIENT_ID_BYTES];
    bento_mqtt_config_t config;
    bento_status_t status;

    (void)snprintf(client_id, sizeof(client_id), "%.*s-fert",
                   (int)CLIENT_NAME_MAX, USERNAME);
    bento_mqtt_config_init(&config);
    config.host = BROKER;
    config.host_len = (uint32_t)strlen(BROKER);
    config.port = PORT;
    config.keepalive_s = (uint16_t)KEEPALIVE_S;
    config.client_id = client_id;
    config.client_id_len = (uint32_t)strlen(client_id);
    config.user = USERNAME;
    config.user_len = (uint32_t)strlen(USERNAME);
    config.pass = PASSWORD;
    config.pass_len = (uint32_t)strlen(PASSWORD);
    (void)printf("[MQTT] Connecting to %s:%d ...\r\n", BROKER,
                 (int)PORT);
    status = bento_mqtt_open_start(&config, &farm->broker);
    farm->emulator_gap = status == BENTO_E_UNSUPPORTED;
    if (status == BENTO_OK) {
        status = BENTO_E_IN_PROGRESS;
    }
    while (status == BENTO_E_IN_PROGRESS) {
        status = wait_ms(CONNECT_POLL_MS);
        if (status == BENTO_OK) {
            status = bento_mqtt_open_poll(farm->broker);
        }
    }
    *linked = status == BENTO_OK;
    farm->refused = (status == BENTO_E_PERMISSION) ||
                    (status == BENTO_E_FAILED);
    if (*linked) {
        (void)printf("[MQTT] Connected to %s:%d as '%s'\r\n", BROKER,
                     (int)PORT, client_id);
    } else if (farm->broker != 0U) {
        (void)bento_mqtt_close(farm->broker); /* freed either way */
        farm->broker = 0U;
    } else {
        /* no client started */
    }
    return (status == BENTO_E_CANCELLED) ? status : BENTO_OK;
}

static void show_status(const screen_t *screen, const char *text,
                        uint32_t color)
{
    set_color(screen, SLOT_STATUS, color);
    set_text(screen, SLOT_STATUS, text);
}

/* mqtt.subscribe(): True or False. A lost link raises there, which
 * nothing catches: that status ends the program here. */
static bento_status_t subscribe_cmd(const farm_t *farm,
                                    bool *subscribed)
{
    uint8_t granted_qos = 0U;
    bento_status_t status = bento_mqtt_subscribe(
        farm->broker, farm->topic_cmd,
        (uint32_t)strlen(farm->topic_cmd), 0U, &granted_qos);

    *subscribed = status == BENTO_OK;
    if (status == BENTO_OK) {
        (void)printf("[MQTT] Subscribed to '%s' (QoS=%d)\r\n",
                     farm->topic_cmd, (int)granted_qos);
    } else if (status == BENTO_E_FAILED) {
        (void)printf("[MQTT] subscribe rejected by broker\r\n");
    } else {
        /* a failure the binding prints with a cy code */
    }
    return (status == BENTO_E_SESSION) ? status : BENTO_OK;
}

/* The BENTO Emulator answers MQTT from C with E_UNSUPPORTED: one
 * label (two lines, as the Emulator does not wrap) and one console
 * line say so, then the run stops as for a broker that does not
 * answer. */
static bento_status_t show_emulator_gap(const screen_t *screen)
{
    static const char notice[] =
        "MQTT จาก C ยังไม่มีใน BENTO Emulator\nให้รันบน Dev Kit หรือ Eva Kit";
    static const char console_line[] =
        "MQTT จาก C ยังไม่มีใน BENTO Emulator ให้รันบน Dev Kit หรือ Eva Kit";
    bento_ui_widget_args_t args;
    bento_ui_id_t label = 0U;
    bento_status_t status;

    bento_ui_widget_args_init(&args);
    args.text = notice;
    args.text_len = (uint32_t)strlen(notice);
    args.x = GAP_X;
    args.y = GAP_Y;
    args.w = GAP_W;
    args.h = GAP_H;
    args.color = COL_BAD;
    args.font_px = GAP_PX;
    status = bento_ui_label_create(screen->ui, &args, &label);
    (void)printf(
        "%s / MQTT from C is not in the BENTO Emulator yet: run "
        "it on a Dev Kit or Eva Kit.\n",
        console_line);
    drain_events(screen);
    return status;
}

/* WiFi, an address, the broker and the subscribe; *problem says
 * which step failed, or stays NULL. */
static bento_status_t connect_farm(farm_t *farm, const char **problem)
{
    bool joined = false;
    bool linked = false;
    bool subscribed = false;
    bento_status_t status;

    *problem = NULL;
    show_status(&farm->screen, "ต่อ WiFi...", COL_WARN);
    drain_events(&farm->screen); /* the line shows before the wait */
    status = join_wifi(&joined);
    if ((status == BENTO_OK) && (!joined || !has_address())) {
        *problem = "WiFi ไม่ติด: ตรวจชื่อ/รหัส";
    }
    if ((status == BENTO_OK) && (*problem == NULL)) {
        status = open_broker(farm, &linked); /* one try */
    }
    if ((status == BENTO_OK) && farm->emulator_gap) {
        status = show_emulator_gap(&farm->screen);
    }
    if ((status == BENTO_OK) && linked) {
        status = subscribe_cmd(farm, &subscribed);
    }
    if ((status == BENTO_OK) && (*problem == NULL) && !linked) {
        *problem = farm->refused
                       ? "broker ปฏิเสธ: ตรวจชื่อผู้ใช้กับรหัสบนบัตร"
                       : "ต่อ broker ไม่ได้ ตรวจเน็ตกับพอร์ต";
    }
    if ((status == BENTO_OK) && (*problem == NULL) && !subscribed) {
        *problem =
            "subscribe ไม่ผ่าน: topic ต้องอยู่ใต้ bento/<ชื่อผู้ใช้>/";
    }
    return status;
}

/* get_message(): every message waiting, keeping the newest. */
static bool take_newest(uint32_t broker, message_t *message)
{
    char topic[TOPIC_KEEP]; /* the program never reads the topic */
    bento_mqtt_msg_t info;
    bool found = false;
    bool more = true;

    while (more) {
        bento_mqtt_msg_init(&info);
        more =
            bento_mqtt_poll(broker, &info, topic, sizeof(topic),
                            message->payload, PAYLOAD_KEEP) == BENTO_OK;
        if (more) {
            message->len = info.payload_len;
            found = true;
        }
    }
    return found;
}

/* ---- 5) หน้าจอ ---- */

static void fill_args(bento_ui_widget_args_t *args,
                      const widget_spec_t *spec)
{
    bento_ui_widget_args_init(args);
    if (spec->text != NULL) {
        args->text = spec->text;
        args->text_len = (uint32_t)strlen(spec->text);
    }
    args->x = spec->x;
    args->y = spec->y;
    args->w = spec->w;
    args->h = spec->h;
    args->color = spec->color;
    args->min_val = spec->min;
    args->max_val = spec->max;
    args->font_px = spec->value;
}

/* A card: a rounded Panel, then its title inside the top left. */
static bento_status_t add_card(bento_ui_t *ui,
                               const widget_spec_t *spec)
{
    bento_ui_widget_args_t args;
    bento_ui_id_t id = 0U;
    bento_status_t status;

    fill_args(&args, spec);
    args.text = NULL;
    args.text_len = 0U;
    status = bento_ui_panel_create(ui, &args, &id);
    if (status == BENTO_OK) {
        bento_ui_widget_args_init(&args);
        args.text = spec->text;
        args.text_len = (uint32_t)strlen(spec->text);
        args.x = (int16_t)(spec->x + CARD_TITLE_DX);
        args.y = (int16_t)(spec->y + CARD_TITLE_DY);
        args.color = CARD_TITLE_COLOR;
        args.font_px = TITLE_PX;
        status = bento_ui_label_create(ui, &args, &id);
    }
    return status;
}

static bento_status_t
add_widget(bento_ui_t *ui, const widget_spec_t *spec, bento_ui_id_t *id)
{
    bento_ui_widget_args_t args;
    bento_status_t status;

    fill_args(&args, spec);
    switch (spec->kind) {
    case KIND_CARD:
        status = add_card(ui, spec);
        break;
    case KIND_SEG7:
        status = bento_ui_seg7_create(ui, &args, id);
        break;
    case KIND_PANEL:
        status = bento_ui_panel_create(ui, &args, id);
        break;
    case KIND_BAR: /* made in the theme colour, then .color() */
        args.color = 0U;
        status = bento_ui_bar_create(ui, &args, id);
        if ((status == BENTO_OK) && (spec->color != 0U)) {
            (void)bento_ui_set_color(ui, *id, spec->color); /* setter */
        }
        break;
    case KIND_LED:
        status = bento_ui_led_create(ui, &args, id);
        break;
    case KIND_CHART:
        status = bento_ui_chart_create(ui, &args, id);
        break;
    default:
        status = bento_ui_label_create(ui, &args, id);
        break;
    }
    return status;
}

/* The screen above the sacks, in the .py's order. */
static const widget_spec_t *top_widgets(size_t *count)
{
    static const widget_spec_t widgets[] = {
        {KIND_LABEL, SLOT_NONE, "โกดังปุ๋ย  กระสอบไหนจะจับก้อน", 12, 4,
         AUTO_PX, AUTO_PX, COL_HAZ, 0, 0, 24},
        {KIND_CARD, SLOT_NONE, "กระสอบ 3 ชนิด เทียบเกณฑ์ของตัวเอง", 12, 40,
         510, 250, COL_CARD, COL_EDGE, CARD_RADIUS, CARD_BORDER}};

    *count = sizeof(widgets) / sizeof(widgets[0]);
    return widgets;
}

/* The screen after the sacks; card() is one KIND_CARD row. */
static const widget_spec_t *bottom_widgets(size_t *count)
{
    static const widget_spec_t widgets[] = {
        {KIND_CHART, SLOT_CHART, NULL, 12, 298, 510, 54, COL_HAZ, 0,
         RH_FULL, 0},
        {KIND_CARD, SLOT_NONE, "ห้องเก็บตอนนี้", 532, 40, 248, 140,
         COL_CARD, COL_EDGE, CARD_RADIUS, CARD_BORDER},
        {KIND_SEG7, SLOT_SEG, "--", 544, 70, 100, 50, COL_HAZ, 0, 0, 0},
        {KIND_LABEL, SLOT_NONE, "%RH", 654, 90, AUTO_PX, AUTO_PX,
         COL_DIM, 0, 0, 16},
        {KIND_LABEL, SLOT_TEMP, "-- C", 700, 72, AUTO_PX, AUTO_PX,
         COL_DIM, 0, 0, 16},
        {KIND_LABEL, SLOT_SUN, "แดด +0", 700, 96, AUTO_PX, AUTO_PX,
         COL_DIM, 0, 0, 20},
        {KIND_LABEL, SLOT_MOOD, "...", 542, 138, AUTO_PX, AUTO_PX,
         COL_WARN, 0, 0, 20},
        {KIND_CARD, SLOT_NONE, "สะสมตั้งแต่เปิดบอร์ด", 532, 188, 248, 106,
         COL_CARD, COL_EDGE, CARD_RADIUS, CARD_BORDER},
        {KIND_LABEL, SLOT_CAKE, "แต้มจับก้อน 0.0", 544, 214, AUTO_PX,
         AUTO_PX, COL_TEXT, 0, 0, 20},
        {KIND_LABEL, SLOT_SPIKE, "ชื้นพุ่ง (ประตูเปิด) 0 ครั้ง", 544, 240,
         AUTO_PX, AUTO_PX, COL_TEXT, 0, 0, 20},
        {KIND_LABEL, SLOT_REPLY, "-", 316, 358, AUTO_PX, AUTO_PX,
         COL_DIM, 0, 0, 20},
        {KIND_LABEL, SLOT_NONE, "เป่าลม = ชื้นขึ้น  SW5 = รับทราบ", 530, 300,
         AUTO_PX, AUTO_PX, COL_DIM, 0, 0, 20},
        {KIND_LABEL, SLOT_STATUS, "กำลังเริ่ม", 12, 358, AUTO_PX, AUTO_PX,
         COL_DIM, 0, 0, 20},
        {KIND_LED, SLOT_MQ, NULL, 600, 10, 16, 16, COL_OK, 0, 0, 0},
        {KIND_LABEL, SLOT_MQ_TEXT, "MQTT: ออฟไลน์", 624, 8, AUTO_PX,
         AUTO_PX, COL_DIM, 0, 0, 20}};

    *count = sizeof(widgets) / sizeof(widgets[0]);
    return widgets;
}

/* The log chart keeps CHART_POINTS readings and gets a second, red
 * series for the limit; add_series raises when it fails. */
static bento_status_t setup_chart(screen_t *screen)
{
    /* a setter's refusal was ignored before too */
    (void)bento_ui_set_prop(screen->ui, screen->ids[SLOT_CHART],
                            (uint8_t)BENTO_UI_PROP_CHART_POINTS,
                            CHART_POINTS);
    return bento_ui_chart_add_series(screen->ui,
                                     screen->ids[SLOT_CHART], COL_BAD,
                                     &screen->limit_series);
}

/* Makes the rows of a table, keeping the ids of the kept ones. */
static bento_status_t
add_table(screen_t *screen, const widget_spec_t *table, size_t count)
{
    bento_ui_id_t unkept = 0U;
    bento_status_t status = BENTO_OK;
    size_t i;

    for (i = 0U; (status == BENTO_OK) && (i < count); i++) {
        const uint8_t slot = table[i].slot;

        status = add_widget(screen->ui, &table[i],
                            (slot == (uint8_t)SLOT_NONE)
                                ? &unkept
                                : &screen->ids[slot]);
        if ((status == BENTO_OK) && (table[i].kind == KIND_CHART)) {
            status = setup_chart(screen);
        }
    }
    return status;
}

/* A widget spec with no text, no range and the theme's value. */
static void start_spec(widget_spec_t *spec, uint8_t kind, uint32_t slot,
                       int16_t x, int16_t y)
{
    (void)memset(spec, 0, sizeof(*spec));
    spec->kind = kind;
    spec->slot = (uint8_t)slot;
    spec->x = x;
    spec->y = y;
    spec->w = AUTO_PX;
    spec->h = AUTO_PX;
}

/* One sack: its status dot, its bar, its short name (in the hazard
 * colour for this program's CROP) and its percent line. */
static bento_status_t add_sack(screen_t *screen, int32_t sack,
                               int32_t crop_index)
{
    static const char *const short_names[CROP_COUNT] = {
        "ยูเรีย", "สูตรผสม", "อินทรีย์"};
    const int16_t x = (int16_t)(SACK_X + (sack * SACK_STEP_PX));
    widget_spec_t spec;
    bento_status_t status;

    start_spec(&spec, KIND_PANEL, SLOT_DOT + (uint32_t)sack,
               (int16_t)(x + DOT_DX), DOT_Y);
    spec.w = DOT_PX;
    spec.h = DOT_PX;
    spec.color = COL_OK;
    spec.min = COL_OK;
    spec.max = DOT_RADIUS;
    status = add_table(screen, &spec, 1U);
    if (status == BENTO_OK) {
        start_spec(&spec, KIND_BAR, SLOT_SACK + (uint32_t)sack, x,
                   SACK_Y);
        spec.w = SACK_W;
        spec.h = SACK_H;
        spec.max = SACK_MAX;
        status = add_table(screen, &spec, 1U);
    }
    if (status == BENTO_OK) {
        start_spec(&spec, KIND_LABEL, SLOT_NONE, x, SACK_NAME_Y);
        spec.text = short_names[sack];
        spec.color = (sack == crop_index) ? COL_HAZ : COL_DIM;
        spec.value = SACK_NAME_PX;
        status = add_table(screen, &spec, 1U);
    }
    if (status == BENTO_OK) {
        start_spec(&spec, KIND_LABEL, SLOT_PERCENT + (uint32_t)sack, x,
                   SACK_PERCENT_Y);
        spec.text = "--";
        spec.color = COL_DIM;
        spec.value = SACK_PERCENT_PX;
        status = add_table(screen, &spec, 1U);
    }
    return status;
}

static bento_status_t build_screen(screen_t *screen, int32_t crop_index)
{
    const widget_spec_t *table = NULL;
    size_t count = 0U;
    int32_t sack;
    bento_status_t status = bento_ui_screen_default(screen->ui);

    if (status == BENTO_OK) {
        status = wait_ms(SETTLE_MS);
    }
    if (status == BENTO_OK) {
        table = top_widgets(&count);
        status = add_table(screen, table, count);
    }
    for (sack = 0; (status == BENTO_OK) && (sack < CROP_COUNT);
         sack++) {
        status = add_sack(screen, sack, crop_index);
    }
    if (status == BENTO_OK) {
        table = bottom_widgets(&count);
        status = add_table(screen, table, count);
    }
    if (status == BENTO_OK) {
        drain_events(screen);
    }
    return status;
}

static void show_link(const screen_t *screen, bool linked)
{
    set_value(screen, SLOT_MQ, linked ? 1 : 0);
    set_text(screen, SLOT_MQ_TEXT,
             linked ? "MQTT: ต่อแล้ว" : "MQTT: ออฟไลน์");
}

static void show_reply(const screen_t *screen, const watch_t *watch,
                       const char *text, uint32_t color)
{
    char line[TEXT_BYTES];

    (void)snprintf(line, sizeof(line), "แจ้งแล้ว %" PRId32 " ครั้ง  %s",
                   watch->alerts, text);
    set_color(screen, SLOT_REPLY, color);
    set_text(screen, SLOT_REPLY, line);
}

/* The chart's limit line at this crop's RH limit. */
static void show_crop(const screen_t *screen, const watch_t *watch)
{
    /* set_next() sends and forgets (modui.c) */
    (void)bento_ui_chart_set_next(screen->ui, screen->ids[SLOT_CHART],
                                  screen->limit_series,
                                  watch->lim[LIM_H_HI]);
}

/* RH on the chart's 0-100 scale. */
static int32_t clamp_percent(bento_real_t rh)
{
    bento_real_t kept = rh;

    if (kept < (bento_real_t)0.0) {
        kept = (bento_real_t)0.0;
    } else if (kept > (bento_real_t)RH_FULL) {
        kept = (bento_real_t)RH_FULL;
    } else {
        /* already 0-100 */
    }
    return (int32_t)kept;
}

/* 0 under a sack's limit, 1 up to SACK_FAR_RH over, 2 beyond. */
static uint32_t sack_state(bento_real_t rh, int32_t h_hi)
{
    uint32_t state = 2U;

    if (rh <= (bento_real_t)h_hi) {
        state = 0U;
    } else if (rh <= (bento_real_t)(h_hi + SACK_FAR_RH)) {
        state = 1U;
    } else {
        /* far over */
    }
    return state;
}

/* Each sack against its own limit: the bar (capped at SACK_MAX), the
 * dot's colour and the percent of the limit. */
static void show_sacks(const screen_t *screen, bento_real_t rh,
                       const uint32_t *level_colors)
{
    char line[TEXT_BYTES];
    uint32_t i;

    for (i = 0U; i < (uint32_t)CROP_COUNT; i++) {
        const int32_t h_hi = CROPS[i].limits[LIM_H_HI];
        const bento_real_t scaled = rh * (bento_real_t)RH_FULL;
        const bento_real_t percent = scaled / (bento_real_t)h_hi;

        set_value(screen, SLOT_SACK + i,
                  (percent < (bento_real_t)SACK_MAX) ? (int32_t)percent
                                                     : SACK_MAX);
        set_color(screen, SLOT_DOT + i,
                  level_colors[sack_state(rh, h_hi)]);
        (void)snprintf(line, sizeof(line),
                       "%" PRId32 "%% ของเกณฑ์ %" PRId32,
                       (int32_t)percent, h_hi);
        set_text(screen, SLOT_PERCENT + i, line);
    }
}

/* The room card: RH, the temperature, the sun and the mood. */
static void show_room(const screen_t *screen, const reading_t *reading,
                      const verdict_t *verdict, uint32_t color)
{
    static const char *const moods[LEVEL_COUNT] = {
        "แห้งดี ปุ๋ยร่วน", "เริ่มชื้น: ", "จับก้อนแล้ว: "};
    char real[BENTO_FMT_BUF_SIZE];
    char line[TEXT_BYTES];
    uint32_t length = 0U;

    (void)snprintf(line, sizeof(line), "%" PRId32,
                   (int32_t)reading->rh);
    set_text(screen, SLOT_SEG, line);
    /* a BENTO_FMT_BUF_SIZE buffer always fits */
    (void)bento_fmt_real_precision(real, sizeof(real), reading->temp_c,
                                   1, &length);
    (void)snprintf(line, sizeof(line), "%s C", real);
    set_text(screen, SLOT_TEMP, line);
    (void)snprintf(line, sizeof(line), "แดด +%" PRId32, reading->sun_c);
    set_text(screen, SLOT_SUN, line);
    set_color(screen, SLOT_MOOD, color);
    (void)snprintf(line, sizeof(line), "%s%s", moods[verdict->level],
                   (verdict->level == LEVEL_OK) ? ""
                                                : verdict->why_thai);
    set_text(screen, SLOT_MOOD, line);
}

/* The totals card and one more chart point. */
static void show_totals(const screen_t *screen, const watch_t *watch,
                        bento_real_t rh)
{
    char real[BENTO_FMT_BUF_SIZE];
    char line[TEXT_BYTES];
    uint32_t length = 0U;

    /* a BENTO_FMT_BUF_SIZE buffer always fits */
    (void)bento_fmt_real_precision(real, sizeof(real), watch->cake, 1,
                                   &length);
    (void)snprintf(line, sizeof(line), "แต้มจับก้อน %s", real);
    set_text(screen, SLOT_CAKE, line);
    (void)snprintf(line, sizeof(line), "ชื้นพุ่ง (ประตูเปิด) %" PRId32 " ครั้ง",
                   watch->spikes);
    set_text(screen, SLOT_SPIKE, line);
    /* set_next() sends and forgets (modui.c) */
    (void)bento_ui_chart_set_next(screen->ui, screen->ids[SLOT_CHART],
                                  0U, clamp_percent(rh));
    (void)bento_ui_chart_set_next(screen->ui, screen->ids[SLOT_CHART],
                                  screen->limit_series,
                                  watch->lim[LIM_H_HI]);
}

static void show_reading(const screen_t *screen, const watch_t *watch,
                         const reading_t *reading,
                         const verdict_t *verdict)
{
    static const uint32_t level_colors[LEVEL_COUNT] = {COL_OK, COL_WARN,
                                                       COL_BAD};

    show_sacks(screen, reading->rh, level_colors);
    show_room(screen, reading, verdict, level_colors[verdict->level]);
    show_totals(screen, watch, reading->rh);
}

/* The box is deleted by message only (modui.c sends and forgets). */
static void close_box(screen_t *screen)
{
    if (screen->has_box) {
        (void)bento_ui_delete(screen->ui, screen->box);
        screen->has_box = false;
    }
}

/* A MsgBox takes 126 bytes at most. */
static bento_status_t open_box(screen_t *screen,
                               const verdict_t *verdict)
{
    char text[TEXT_BYTES];
    bento_ui_widget_args_t args;
    bento_status_t status;

    (void)snprintf(text, sizeof(text),
                   "ปุ๋ยจับก้อน!\n%s\nSW5 / ack = รับทราบ",
                   verdict->why_thai);
    bento_ui_widget_args_init(&args);
    args.text = text;
    args.text_len = (uint32_t)strlen(text);
    args.x = BOX_X;
    args.y = BOX_Y;
    args.w = BOX_W;
    args.h = BOX_H;
    args.font_px = 0;
    status = bento_ui_msgbox_create(screen->ui, &args, &screen->box);
    screen->has_box = status == BENTO_OK;
    return status;
}

/* ---- 6) โปรแกรมหลัก ---- */

/* The .py's stop(): the matrix and the box cleared, the reason on
 * the screen, then the program ends (halted). */
static bento_status_t stop_here(farm_t *farm, const char *text,
                                uint32_t color)
{
    screen_t *screen = &farm->screen;
    bento_status_t status;

    show_link(screen, false);
    status = bento_rgbmatrix_scroll(
        NULL, 0U, BENTO_RGBMATRIX_SCROLL_COLOR_DEFAULT,
        BENTO_RGBMATRIX_SCROLL_MS_DEFAULT);
    if (status == BENTO_OK) {
        status = bento_rgbmatrix_clear();
    }
    if (status == BENTO_OK) {
        close_box(screen);
        show_status(screen, text, color);
        drain_events(screen);
    }
    farm->halted = true;
    return status;
}

/* send(): false only when the link is gone (publish raises then);
 * a publish the network refuses answers False, which send ignores. */
static bool send_event(const farm_t *farm, const reading_t *reading,
                       const verdict_t *verdict)
{
    char payload[PAYLOAD_BYTES];
    char temp_c[BENTO_FMT_BUF_SIZE];
    char rh[BENTO_FMT_BUF_SIZE];
    char cake[BENTO_FMT_BUF_SIZE];
    uint32_t length = 0U;
    const watch_t *watch = &farm->watch;

    /* a BENTO_FMT_BUF_SIZE buffer always fits */
    (void)bento_fmt_real(temp_c, sizeof(temp_c),
                         round_tenths(reading->temp_c), &length);
    (void)bento_fmt_real(rh, sizeof(rh), round_tenths(reading->rh),
                         &length);
    (void)bento_fmt_real(cake, sizeof(cake), round_tenths(watch->cake),
                         &length);

    (void)snprintf(
        payload, sizeof(payload),
        "{\"id\": \"%s\", \"crop\": \"%s\", \"level\": %" PRId32
        ", \"alert\": \"%s\", \"temp_c\": %s, \"rh\": %s, "
        "\"sun_c\": %" PRId32 ", \"cake_pts\": %s, \"spikes\": %" PRId32
        "}",
        USERNAME, watch->crop->code, verdict->level, verdict->why_english,
        temp_c, rh, reading->sun_c, cake, watch->spikes);
    return bento_mqtt_publish(farm->broker, farm->topic_event,
                              (uint32_t)strlen(farm->topic_event),
                              (const uint8_t *)payload,
                              (uint32_t)strlen(payload), 0U,
                              0U) != BENTO_E_SESSION;
}

/* The level changed: send first, then the matrix, the tune, the ack
 * line and, at level 2, the alert box. */
static bento_status_t on_level(farm_t *farm, const reading_t *reading,
                               const verdict_t *verdict)
{
    static const char *const words[LEVEL_COUNT] = {"DRY", "DAMP",
                                                   "CAKE"};
    static const int32_t colors[LEVEL_COUNT] = {BENTO_RGBMATRIX_GREEN,
                                                BENTO_RGBMATRIX_YELLOW,
                                                BENTO_RGBMATRIX_RED};
    static const uint32_t tunes[LEVEL_COUNT] = {TUNE_GOOD, TUNE_TAP,
                                                TUNE_EMPTY};
    const int32_t level = verdict->level;
    const bool bad = level == LEVEL_BAD;
    bento_status_t status = BENTO_OK;

    farm->watch.level = level;
    farm->watch.acked = level < LEVEL_BAD;
    farm->watch.alerts++;
    if (!send_event(farm, reading, verdict)) {
        status = stop_here(farm, "สายหลุดตอนส่ง", COL_BAD);
    }
    if (going_on(status, farm)) {
        status = bento_rgbmatrix_scroll(words[level],
                                        (uint32_t)strlen(words[level]),
                                        colors[level], SCROLL_MS);
    }
    if (going_on(status, farm)) {
        status = beep(farm->screen.ui, tunes[level]);
    }
    if (going_on(status, farm)) {
        show_reply(&farm->screen, &farm->watch,
                   bad ? "รอคนเฝ้าโกดัง" : "ส่งแล้ว",
                   bad ? (uint32_t)COL_BAD : (uint32_t)COL_DIM);
        close_box(&farm->screen);
        if (bad) {
            status = open_box(&farm->screen, verdict);
        }
    }
    return status;
}

/* RH of the last SPIKE_S readings, the newest last. */
static void remember_rh(watch_t *watch, bento_real_t rh)
{
    uint32_t i;

    if (watch->history_len < (uint32_t)SPIKE_S) {
        watch->history[watch->history_len] = rh;
        watch->history_len++;
    } else {
        for (i = 1U; i < (uint32_t)SPIKE_S; i++) {
            watch->history[i - 1U] = watch->history[i];
        }
        watch->history[SPIKE_S - 1] = rh;
    }
}

/* Caking points, and a humidity spike against SPIKE_S readings ago
 * (counted once until the rise falls back). */
static void track(watch_t *watch, bento_real_t rh)
{
    const bento_real_t over = rh - (bento_real_t)watch->lim[LIM_H_HI];
    bento_real_t rise;

    if (over > (bento_real_t)0.0) {
        watch->cake += over / (bento_real_t)S_PER_MIN;
    }
    remember_rh(watch, rh);
    rise = rh - watch->history[0];
    if ((rise >= (bento_real_t)SPIKE_RH) && !watch->in_spike) {
        watch->spikes++;
        watch->in_spike = true;
    } else if (rise < (bento_real_t)SPIKE_CLEAR_RH) {
        watch->in_spike = false;
    } else {
        /* still rising, or still high */
    }
}

/* *alerted when the level changed and was just reported. A sensor
 * that cannot be read is tried again in the next round. */
static bento_status_t read_and_judge(farm_t *farm, bool *alerted)
{
    reading_t reading = {(bento_real_t)0.0, (bento_real_t)0.0, 0};
    verdict_t verdict;
    uint16_t raw = 0U;
    bento_status_t status = bento_pots_read(SUN_POT, &raw);

    *alerted = false;
    if (status == BENTO_OK) {
        /* VR3 = แดดบนหลังคาโกดัง +0..10 C */
        reading.sun_c = ((int32_t)raw * SUN_MAX_C) / POT_FULL;
        farm->watch.has_reading = read_climate(&reading);
    }
    if ((status == BENTO_OK) && farm->watch.has_reading) {
        reading.temp_c += (bento_real_t)reading.sun_c;
        track(&farm->watch, reading.rh);
        judge(&reading, farm->watch.lim, &verdict);
        show_reading(&farm->screen, &farm->watch, &reading, &verdict);
    }
    if ((status == BENTO_OK) && farm->watch.has_reading &&
        (verdict.level != farm->watch.level)) {
        status = on_level(farm, &reading, &verdict);
        *alerted = true;
    }
    return status;
}

/* A command from the app: *confirmed for "ack"; "set" takes a new t_hi
 * in a sensible range; anything else is ignored quietly. */
static bento_status_t on_command(farm_t *farm, const message_t *message,
                                 bool *confirmed)
{
    watch_t *watch = &farm->watch;
    command_t command;
    int32_t t_hi = 0;
    bento_status_t status = BENTO_OK;

    if (read_command(message, &command)) {
        *confirmed = cmd_is(message, &command, "ack");
        if (cmd_is(message, &command, "set") && command.has_t_hi &&
            value_as_int(message, &command.t_hi, &t_hi) &&
            (watch->lim[LIM_T_LO] < t_hi) && (t_hi <= T_HI_MAX)) {
            watch->lim[LIM_T_HI] = t_hi;
            watch->level = LEVEL_NONE; /* judge again, report at once */
            watch->has_reading = false;
            show_crop(&farm->screen, watch);
            status = beep(farm->screen.ui, TUNE_TAP);
        }
    }
    return status;
}

/* SW5 = acknowledged at the store, without the network; a press counts
 * when the button has just gone down. */
static bento_status_t check_button(farm_t *farm, timers_t *timers,
                                   bool *confirmed)
{
    bool down = false;
    bento_status_t status =
        bento_buttons_pressed(CONFIRM_BUTTON, &down);

    if ((status == BENTO_OK) && down && !timers->was_down) {
        *confirmed = true;
        if (farm->watch.acked) { /* nothing to acknowledge yet */
            show_reply(&farm->screen, &farm->watch, "ยังไม่มีเหตุเตือน",
                       COL_DIM);
            status = beep(farm->screen.ui, TUNE_TAP);
        }
    }
    timers->was_down = down;
    return status;
}

/* Acknowledged: the beeping stops, the box closes, the matrix says
 * ACK. */
static bento_status_t acknowledge(farm_t *farm)
{
    static const char done_word[] = "ACK";
    bento_status_t status;

    farm->watch.acked = true;
    close_box(&farm->screen);
    show_reply(&farm->screen, &farm->watch, "รับทราบแล้ว", COL_OK);
    status =
        bento_rgbmatrix_scroll(done_word, (uint32_t)strlen(done_word),
                               BENTO_RGBMATRIX_CYAN, SCROLL_MS);
    if (status == BENTO_OK) {
        status = beep(farm->screen.ui, TUNE_TAP);
    }
    return status;
}

/* The inbox every round, the button, then an acknowledgement. */
static bento_status_t handle_inputs(farm_t *farm, timers_t *timers)
{
    message_t message;
    bool confirmed = false;
    bento_status_t status = BENTO_OK;

    if (take_newest(farm->broker, &message)) {
        status = on_command(farm, &message, &confirmed);
    }
    if (status == BENTO_OK) {
        status = check_button(farm, timers, &confirmed);
    }
    if ((status == BENTO_OK) && confirmed && !farm->watch.acked) {
        status = acknowledge(farm);
    }
    return status;
}

/* One round: listen every POLL_MS, read the sensor every READ_MS,
 * and beep every BEEP_MS while level 2 waits for an ack. */
static bento_status_t run_round(farm_t *farm, timers_t *timers)
{
    const uint32_t now_ms = bento_time_ticks_ms();
    bool alerted = false;
    bento_status_t status = handle_inputs(farm, timers);

    if (status == BENTO_OK) {
        drain_events(&farm->screen);
    }
    if ((status == BENTO_OK) &&
        (!farm->watch.has_reading ||
         (bento_time_ticks_diff(now_ms, timers->read_ms) >= READ_MS))) {
        timers->read_ms = now_ms;
        status = read_and_judge(farm, &alerted);
        if (alerted) {
            timers->beep_ms = now_ms;
        }
    }
    if (going_on(status, farm) && (farm->watch.level == LEVEL_BAD) &&
        !farm->watch.acked &&
        (bento_time_ticks_diff(now_ms, timers->beep_ms) >= BEEP_MS)) {
        timers->beep_ms = now_ms;
        status = beep(farm->screen.ui, TUNE_BAD);
    }
    if (going_on(status, farm)) {
        status = wait_ms(POLL_MS);
    }
    return status;
}

static bento_status_t watch_house(farm_t *farm)
{
    const uint32_t start_ms = bento_time_ticks_ms();
    timers_t timers = {start_ms, start_ms, false};
    bento_status_t status = BENTO_OK;

    while (going_on(status, farm) &&
           (bento_time_ticks_diff(bento_time_ticks_ms(), start_ms) <
            RUN_MS)) {
        status = run_round(farm, &timers);
    }
    if (going_on(status, farm)) {
        char line[TEXT_BYTES];
        char real[BENTO_FMT_BUF_SIZE];
        uint32_t length = 0U;

        /* a BENTO_FMT_BUF_SIZE buffer always fits */
        (void)bento_fmt_real_precision(real, sizeof(real),
                                       farm->watch.cake, 1, &length);
        (void)snprintf(line, sizeof(line), "จบรอบ แต้มจับก้อน %s", real);
        status = stop_here(farm, line, COL_DIM);
    }
    return status;
}

static void start_watch(watch_t *watch, const crop_t *crop)
{
    watch->crop = crop;
    (void)memcpy(watch->lim, crop->limits, sizeof(watch->lim));
    watch->level = LEVEL_NONE;
    watch->acked = true;
    watch->alerts = 0;
    watch->has_reading = false;
    watch->cake = (bento_real_t)0.0;
    watch->spikes = 0;
    watch->history_len = 0U;
    watch->in_spike = false;
}

/* From the settings check to the end of the run; each step runs only
 * while nothing has stopped the program. */
static bento_status_t run_farm(farm_t *farm, int32_t crop_index)
{
    char line[TEXT_BYTES];
    const char *problem = NULL;
    bento_status_t status = BENTO_OK;

    if (crop_index < 0) {
        status = stop_here(farm, "แก้ CROP ให้ตรงกับ CROPS", COL_BAD);
    }
    if (going_on(status, farm)) {
        start_watch(&farm->watch, &CROPS[crop_index]);
        show_crop(&farm->screen, &farm->watch);
        problem = settings_problem();
        if (problem != NULL) {
            status = stop_here(farm, problem, COL_BAD);
        }
    }
    if (going_on(status, farm)) {
        status = connect_farm(farm, &problem);
    }
    if (going_on(status, farm) && (problem != NULL)) {
        status = stop_here(farm, problem, COL_BAD);
    }
    if (going_on(status, farm)) {
        show_link(&farm->screen, true);
        (void)snprintf(line, sizeof(line), "เฝ้า%sอยู่", CROP);
        show_status(&farm->screen, line, COL_OK);
        status = watch_house(farm);
    }
    return status;
}

int main(void)
{
    const int32_t crop_index = find_crop();
    farm_t farm;
    bento_status_t status;

    (void)memset(&farm, 0, sizeof(farm));
    farm.screen.ui = bento_runtime_get_ui();
    (void)snprintf(farm.topic_event, sizeof(farm.topic_event),
                   "bento/%s/event", USERNAME);
    (void)snprintf(farm.topic_cmd, sizeof(farm.topic_cmd),
                   "bento/%s/cmd", USERNAME);
    /* sent and forgotten; E_UNSUPPORTED is the hasattr() that fails */
    (void)bento_ui_sfx_volume_set(farm.screen.ui, SPEAKER);
    status = build_screen(&farm.screen, crop_index);
    if (status == BENTO_OK) {
        status = run_farm(&farm, crop_index);
    }
    if (farm.broker != 0U) {
        (void)bento_mqtt_close(farm.broker); /* the finally's except */
    }
    (void)printf("[MQTT] Disconnected\r\n");
    return (status == BENTO_E_CANCELLED) ? 0 : (int)status;
}
