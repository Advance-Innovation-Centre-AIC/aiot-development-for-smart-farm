/*
 * sf2_03_practise.c -- แบบฝึกเติมโค้ด (Code Quest ระดับ 3):
 * ตรวจคำสั่งปั๊มก่อนแตะของจริง
 * (Fill-in exercise: check a pump command before it touches anything
 * real)
 *
 * วิธีเล่น: โค้ดเหมือน sf2_03_remote_pump.c ทุกบรรทัด ยกเว้น 3 ช่อง
 * FILL_A, FILL_B (ใน pump_seconds) และ FILL_C (ใน decide_pump) แทนแต่ละ
 * ช่องด้วยชื่อที่ถูก รันแล้ว self_test() ตรวจ 8 กรณีก่อนเปิดจอ ผ่าน =
 * "ผ่าน!" ไม่ผ่าน = บอกกรณีที่ผิดแล้วหยุด เฉลย: practise/solutions/
 * sf2_03_practise_solution.c แก้ WIFI_SSID WIFI_PASS USERNAME และ
 * PASSWORD ก่อนรัน (ตรวจกฎได้โดยไม่ต้องต่อเน็ต)
 *
 * broker ห้องเรียน broker.bentoedge.com ต้องมีบัญชี ห้ามส่งของลับ:
 * ชื่อผู้ใช้ดูที่ /me รหัสผ่านใช้รหัสบนบัตร ถ้าไม่ได้รับบัตร บัตรหาย
 * หรือลืม ให้กด ขอรหัสผ่าน MQTT ใหม่ ที่ /me (ได้รหัสใหม่ แสดงครั้งเดียว
 * รหัสเดิมใช้ไม่ได้ทันที) ภาษา C ยังไม่มี TLS: ใช้พอร์ต 1884 แบบไม่เข้ารหัส
 * พร้อมบัญชี ส่วน .py ใช้พอร์ต 8886 แบบ TLS
 *
 * How to play: the same program as sf2_03_remote_pump.c, line for
 * line, but for three blanks: FILL_A and FILL_B in pump_seconds() and
 * FILL_C in decide_pump(). Replace each with the right name. Before
 * the screen opens, self_test() checks 8 commands: all right prints
 * "ผ่าน!", a wrong one is printed and the program ends. Set WIFI_SSID,
 * WIFI_PASS, USERNAME and PASSWORD first (the rules are checked
 * without a network).
 *
 * The class broker broker.bentoedge.com needs an account; never send
 * secrets. The username is shown at /me; the password is the one on
 * the card; with no card, a lost card or a forgotten password, press
 * "request a new MQTT password" at /me (the new password is shown
 * once and the old one stops working at once). The C library has no
 * TLS yet: port 1884, not encrypted, with the account; the .py uses
 * port 8886 with TLS.
 *
 * Twin of sf2_03_practise.py
 * (aiot-development-for-smart-farm/s2/practise/sf2_03_practise.py).
 * Style: CLEAN_C.md. Differs from the original:
 *   - json.loads is a small reader here. It reads JSON as
 *     MicroPython's json does (a ',' or ':' is skipped like a space)
 *     and finds the top-level keys the program asks for; nesting
 *     deeper than JSON_DEPTH_MAX counts as not JSON. The payload's
 *     bytes are not checked as UTF-8. str() of a real number, a list
 *     or an object is its JSON text; [:n] cuts n UTF-8 characters.
 *   - json.dumps is snprintf: the keys come in the order written,
 *     where MicroPython's dict may order them differently (the web
 *     app reads them by name).
 *   - wifi.connect() and mqtt.connect() print lines of their own; the
 *     C calls print nothing. An SSID or password the radio cannot
 *     take counts as a failed join, as it does there.
 *   - No TLS: PORT is 1884 and USE_TLS is false (static const bool),
 *     where the .py has 8886 and True. If USE_TLS were true the
 *     connect would answer BENTO_E_UNSUPPORTED and the program says
 *     so on the screen and ends.
 *   - The MQTT client id is USERNAME + "-pump", but the C library
 *     takes 23 bytes (the .py 31): a longer username is cut and the
 *     "-pump" suffix is kept.
 *   - The connect is made once (the .py does too); the broker's
 *     answer tells "cannot reach" from "refused": a refused login
 *     (BENTO_E_PERMISSION or BENTO_E_FAILED) is the .py's False,
 *     any other failure is its None. A failed connect closes its
 *     client first. A subscribe on a link that has just dropped
 *     counts as refused.
 *   - get_message() keeps one message, the newest; the C client
 *     queues up to four, so each round takes them all and keeps the
 *     newest.
 *   - In the BENTO Emulator, Edge AI/MQTT from C is not available yet:
 *     the program says so and ends, through the original's own
 *     "cannot reach the broker" stop.
 *   - The original's Stop exception travels as BENTO_E_CANCELLED, which
 *     main() turns into 0 as it does the IDE's Stop button.
 *   - The blanks: C has no NameError, so each ____ is a FILL_
 *     constant set to 0 and the file builds; until it is filled,
 *     self_test() names the first case that is still wrong.
 */
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "bento_buttons.h"
#include "bento_gpio.h"
#include "bento_mqtt.h"
#include "bento_pots.h"
#include "bento_rgbmatrix.h"
#include "bento_runtime.h"
#include "bento_time.h"
#include "bento_wifi.h"

/* ---- แก้ก่อนรัน: settings (MISRA deviation CT02) ---- */
/* ตั้งเอง: อังกฤษ/ตัวเลขสั้น ๆ ไม่มีเว้นวรรค */
static const char WIFI_SSID[] = "<ชื่อ Hotspot ของกลุ่ม>";
/* อย่างน้อย 8 ตัว · อย่าส่งไฟล์ที่ใส่รหัสจริงให้ใคร */
static const char WIFI_PASS[] = "<รหัส Hotspot ของกลุ่ม>";
/* จากหน้า broker.bentoedge.com/me (พิมพ์เล็กทั้งหมด) */
static const char USERNAME[] = "<ชื่อผู้ใช้>";
/* รหัสบนบัตร (ไม่ได้บัตร กดขอรหัสใหม่ที่ /me) ห้ามเก็บรหัสจริงลงไฟล์ ก่อนส่งงานแก้กลับ */
static const char PASSWORD[] = "<รหัสผ่านบนบัตร>";
/* ค่าเดิมที่ยังไม่แก้ (ใช้เช็ก) */
static const char USER_UNSET[] = "<ชื่อผู้ใช้>";
static const char PASS_UNSET[] = "<รหัสผ่านบนบัตร>";

/* BENTO Edge Broker ของหลักสูตร ไม่ต้องแก้ */
static const char BROKER[] = "broker.bentoedge.com";
/* ภาษา C ยังไม่มี TLS: พอร์ต 1884 ไม่เข้ารหัส พร้อมบัญชี (.py ใช้ 8886 TLS) */
static const uint16_t PORT = 1884U;
/* ภาษา C ยังไม่มี TLS: ต้องเป็น false (ถ้าเป็น true การต่อจะตอบ BENTO_E_UNSUPPORTED) */
static const bool USE_TLS = false;
/* CLIENT_ID = USERNAME + "-pump" (cut to 23 bytes), built in main() */
/* TOPIC_CMD = "bento/" + USERNAME + "/cmd", built in main() */
/* TOPIC = "bento/" + USERNAME + "/telemetry", built in main() */
/* ---- end of settings ---- */

static const char *const BUTTON_NAMES[] = {"SW5", "SW6"};

enum {
    PUMP_DEFAULT_S = 10,
    PUMP_MAX_S = 30, /* whoever asks for 9999 s gets 30 */
    TANK_MIN = 10,   /* below this the pump would run dry */
    SEND_MS = 5000,
    POLL_MS = 100,
    LISTEN_MS = 1800000
};

enum {
    SPEAKER = 40, /* the speaker, 0-100 % */
    VOLUME = 25   /* each tone, 0-127 */
};

/* The course palette, 0xRRGGBB. */
enum {
    COLOR_TEXT = 0xE8EAED,
    COLOR_DIM = 0x9AA3AF,
    COLOR_CARD = 0x171B22,
    COLOR_OK = 0x30A46C,
    COLOR_WARN = 0xF5A623,
    COLOR_BAD = 0xE5484D,
    COLOR_INFO = 0x4A9EFF
};

/* Times, scales and the link. */
enum {
    SETTLE_MS = 200, /* let the cleared screen settle */
    SAMPLE_MS = 20,  /* a short tap lasts longer than this */
    TONE_MS = 90,
    NOTE_MS = 100,
    MS_PER_S = 1000,
    KNOB_FULL = 4095,
    KNOB_SOIL = 0, /* VR1 */
    KNOB_TANK = 3, /* VR4 */
    PERCENT = 100,
    KEEPALIVE_S = 60,
    WIFI_SLICE_MS = 50,
    MQTT_SLICE_MS = 20,
    SCROLL_MS = 80,
    SAY_CHARS = 20,
    ACT_CHARS = 12
};

/* Text buffers, each sized for the longest text built in it. */
enum {
    TEXT_BYTES = 128,
    NAME_BYTES = 96, /* a topic: bento/<64>/telemetry */
    CLIENT_ID_BYTES = 24,   /* MQTT's 23-byte client id and a NUL */
    CLIENT_NAME_CHARS = 18, /* 23 less the "-pump" that follows */
    SAY_BYTES = 24,
    KEY_BYTES = 16,
    VALUE_TEXT_BYTES = 80, /* after a lead, a 126-byte note is full */
    PAYLOAD_BYTES = 192 /* a 64-byte id and every number */
};

/* The username and the password go to the library as they are: the
 * longest the library takes must still fit every buffer built from
 * them. */
_Static_assert((uint32_t)NAME_BYTES >= (BENTO_MQTT_USER_MAX + 11U + 10U),
               "NAME_BYTES: bento/<username>/ and the longest topic");
_Static_assert((uint32_t)CLIENT_ID_BYTES > BENTO_MQTT_CLIENT_ID_MAX,
               "CLIENT_ID_BYTES: the client id and a NUL must fit");

static const char CLIENT_SUFFIX[] = "-pump";

/* Cards on the screen: a panel and its title. */
enum {
    CARD_RADIUS = 12,
    CARD_BORDER_PX = 1,
    CARD_INSET_X = 12,
    CARD_INSET_Y = 6,
    CARD_TITLE_PX = 20
};

/* The exercise's three blanks: replace each FILL_ with a name. */
enum {
    FILL_A = 0, /* ช่อง A: สั่งมาแปลก ๆ (ไม่ใช่จำนวนเต็มบวก) ใช้กี่วินาที? */
    FILL_B = 0, /* ช่อง B: สั่งนานแค่ไหนก็ได้ไม่เกิน "อะไร"? */
    FILL_C = 0  /* ช่อง C: น้ำในถังต่ำกว่า "อะไร" ห้ามเปิดปั๊ม? */
};

/* ---- sound, Stop and waiting ---- */

typedef enum {
    TUNE_TAP,
    TUNE_START,
    TUNE_STOP,
    TUNE_GOOD,
    TUNE_BAD,
    TUNE_EMPTY,
    TUNE_HIT,
    TUNE_COUNT
} tune_t;

enum {
    TUNE_NOTES_MAX = 3
};

static bento_status_t check_running(bento_status_t status)
{
    bento_status_t result = status;

    if ((result == BENTO_OK) && !bento_runtime_is_running()) {
        result = BENTO_E_CANCELLED;
    }
    return result;
}

static bento_status_t pause_ms(uint32_t ms)
{
    return check_running(bento_time_sleep_ms(ms));
}

/* A 0 ends a tune early. */
static bento_status_t beep(bento_ui_t *ui, tune_t tune)
{
    static const uint8_t tunes[TUNE_COUNT][TUNE_NOTES_MAX] = {
        {76U, 0U, 0U},   {72U, 79U, 0U}, {79U, 72U, 0U},
        {72U, 79U, 84U}, {84U, 76U, 0U}, {84U, 76U, 69U},
        {88U, 0U, 0U}};
    bento_status_t status = BENTO_OK;
    uint32_t i;

    for (i = 0U; (i < (uint32_t)TUNE_NOTES_MAX) &&
                 (status == BENTO_OK) && (tunes[tune][i] != 0U);
         i++) {
        /* fire-and-forget: ui.tone() never reports a refusal */
        (void)bento_ui_sfx_tone(ui, tunes[tune][i],
                                (uint8_t)BENTO_UI_WAVE_SINE,
                                (uint8_t)VOLUME, (uint16_t)TONE_MS);
        status = pause_ms(NOTE_MS);
    }
    return status;
}

/* ---- buttons, the pump light and the knobs ---- */

typedef struct {
    uint32_t index;
    bool down;
    bool clicked;
} button_t;

/* A press counts once, when the button goes down. */
static bento_status_t sample_button(button_t *button)
{
    bool now_down = false;
    const bento_status_t status =
        bento_buttons_pressed(button->index, &now_down);

    if (status == BENTO_OK) {
        if (now_down && !button->down) {
            button->clicked = true;
        }
        button->down = now_down;
    }
    return status;
}

static bool pressed_now(button_t *button)
{
    const bool fired = button->clicked;

    button->clicked = false;
    return fired;
}

/* Waits ms, reading the buttons every SAMPLE_MS so a tap is seen. */
static bento_status_t wait_ms(uint32_t ms, button_t *buttons,
                              uint32_t count)
{
    const uint32_t start_ms = bento_time_ticks_ms();
    bento_status_t status = BENTO_OK;
    uint32_t i;

    while ((status == BENTO_OK) &&
           (bento_time_ticks_diff(bento_time_ticks_ms(), start_ms) <
            (int32_t)ms)) {
        for (i = 0U; (i < count) && (status == BENTO_OK); i++) {
            status = sample_button(&buttons[i]);
        }
        if (status == BENTO_OK) {
            status = pause_ms(SAMPLE_MS);
        }
    }
    return status;
}

typedef struct {
    bool found;
    uint32_t index;
} board_led_t;

/* The LED is found by its name, not its number; a board without that
 * name lends LED 0, and one whose LED cannot be switched has none. */
static board_led_t led_named(const char *name)
{
    const uint32_t count = bento_gpio_num_leds();
    board_led_t led = {false, 0U};
    bool named = false;
    uint32_t i;

    for (i = 0U; (i < count) && !named; i++) {
        const char *led_name = NULL;

        named = (bento_gpio_led_name(i, &led_name) == BENTO_OK) &&
                (led_name != NULL) && (strcmp(led_name, name) == 0);
        if (named) {
            led.index = i;
        }
    }
    led.found =
        (count != 0U) && (bento_gpio_led_off(led.index) == BENTO_OK);
    return led;
}

static bento_status_t set_led(const board_led_t *led, bool on)
{
    bento_status_t status = BENTO_OK;

    if (led->found) {
        status = on ? bento_gpio_led_on(led->index)
                    : bento_gpio_led_off(led->index);
    }
    return status;
}

static bento_status_t knob_percent(uint32_t knob, int32_t *percent)
{
    uint16_t raw = 0U;
    const bento_status_t status = bento_pots_read(knob, &raw);

    *percent = ((int32_t)raw * PERCENT) / KNOB_FULL;
    return status;
}

/* Stops the marquee too, else it keeps running on its own. */
static bento_status_t matrix_off(void)
{
    bento_status_t status = bento_rgbmatrix_scroll(
        "", 0U, BENTO_RGBMATRIX_WHITE, SCROLL_MS);

    if (status == BENTO_OK) {
        status = bento_rgbmatrix_clear();
    }
    return status;
}

/* The matrix is cleared only when the count starts or ends. */
static bento_status_t matrix_countdown(int32_t seconds_left,
                                       int32_t shown)
{
    bento_status_t status = BENTO_OK;

    if ((shown <= 0) || (seconds_left == 0)) {
        status = matrix_off();
    }
    if ((status == BENTO_OK) && (seconds_left != 0)) {
        status =
            bento_rgbmatrix_score(seconds_left, BENTO_RGBMATRIX_BLUE);
    }
    return status;
}

/* ---- widgets ---- */

/* Where a Label goes and how it looks. */
typedef struct {
    int16_t x;
    int16_t y;
    uint32_t color;
    int32_t font_px; /* 0: the default size */
} spot_t;

/* Any other widget: its box, colour and min=, max=, value=. */
typedef struct {
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
    uint32_t color;
    int32_t low;
    int32_t high;
    int32_t value;
} box_t;

static bento_status_t add_label(bento_ui_t *ui, const spot_t *spot,
                                const char *text, bento_ui_id_t *id)
{
    bento_ui_widget_args_t args;

    bento_ui_widget_args_init(&args);
    args.x = spot->x;
    args.y = spot->y;
    args.color = spot->color;
    args.font_px = spot->font_px;
    args.text = text;
    args.text_len = (uint32_t)strlen(text);
    return bento_ui_label_create(ui, &args, id);
}

/* type is a UI_WIDGET_*; text may be NULL. */
static bento_status_t add_box(bento_ui_t *ui, int32_t type,
                              const box_t *box, const char *text,
                              bento_ui_id_t *id)
{
    bento_ui_widget_args_t args;

    bento_ui_widget_args_init(&args);
    args.x = box->x;
    args.y = box->y;
    args.w = box->w;
    args.h = box->h;
    args.color = box->color;
    args.min_val = box->low;
    args.max_val = box->high;
    args.font_px = box->value;
    if (text != NULL) {
        args.text = text;
        args.text_len = (uint32_t)strlen(text);
    }
    return bento_ui_create(ui, (uint8_t)type, &args, id);
}

/* A rounded panel with its border in COLOR_DIM, and its title. */
static bento_status_t add_card(bento_ui_t *ui, const box_t *place,
                               const char *title,
                               bento_ui_id_t *title_id)
{
    const box_t panel = {place->x,    place->y,      place->w,
                         place->h,    COLOR_CARD,    COLOR_DIM,
                         CARD_RADIUS, CARD_BORDER_PX};
    const spot_t heading = {(int16_t)(place->x + CARD_INSET_X),
                            (int16_t)(place->y + CARD_INSET_Y),
                            COLOR_INFO, CARD_TITLE_PX};
    bento_ui_id_t panel_id;
    bento_status_t status =
        add_box(ui, UI_WIDGET_PANEL, &panel, NULL, &panel_id);

    if (status == BENTO_OK) {
        status = add_label(ui, &heading, title, title_id);
    }
    return status;
}

/* MicroPython's widget setters ignore a refusal (modui.c), so these
 * do too. */
static void show_text(bento_ui_t *ui, bento_ui_id_t id,
                      const char *text)
{
    (void)bento_ui_set_text(ui, id, text, (uint32_t)strlen(text));
}

static void show_colored(bento_ui_t *ui, bento_ui_id_t id,
                         uint32_t color, const char *text)
{
    (void)bento_ui_set_color(ui, id, color);
    show_text(ui, id, text);
}

static void show_value(bento_ui_t *ui, bento_ui_id_t id, int32_t value)
{
    (void)bento_ui_set_value(ui, id, value);
}

/* ui.poll() here only lets the screen catch up; no widget listens. */
static void refresh(bento_ui_t *ui)
{
    bento_ui_event_t events[BENTO_UI_POLL_EVENTS_MAX];
    uint32_t count = 0U;

    (void)bento_ui_poll(ui, events, BENTO_UI_POLL_EVENTS_MAX, &count,
                        NULL);
}

/* ---- json.loads, as far as the program reads it ---- */

typedef enum {
    JSON_MISSING,
    JSON_STRING,
    JSON_INT,
    JSON_FLOAT,
    JSON_TRUE,
    JSON_FALSE,
    JSON_NULL,
    JSON_LIST,
    JSON_OBJECT,
    JSON_CLOSE
} json_kind_t;

/* The keys the program reads from a command. */
typedef enum {
    FIELD_CMD,
    FIELD_ON,
    FIELD_N,
    FIELD_SEC,
    FIELD_TEXT,
    FIELD_COUNT
} field_t;

enum {
    JSON_DEPTH_MAX = 16,
    FIELD_NONE = -1,
    UNICODE_ESCAPE_BYTES = 6,
    HEX_DIGITS = 4,
    HEX_LETTER_GAP = 39, /* from '9' + 1 to 'a' */
    HEX_BITS = 4,
    HEX_MASK = 0xF,
    UTF8_SHIFT = 6,
    UTF8_BYTES_MAX = 3,
    UTF8_TWO_BYTES = 0x80,
    UTF8_THREE_BYTES = 0x800,
    UTF8_TOP_BITS = 0xC0,
    UTF8_FOLLOW = 0x80,
    UTF8_LOW_BITS = 0x3F,
    UTF8_LEAD_TWO = 0xC0,
    UTF8_LEAD_THREE = 0xE0,
    ASCII_FIRST = 0x20, /* ' ' */
    ASCII_LAST = 0x7E,  /* '~' */
    DECIMAL = 10
};

typedef struct {
    json_kind_t kind;
    uint32_t start; /* its first byte */
    uint32_t end;   /* one past its last byte */
} json_value_t;

typedef struct {
    const uint8_t *text;
    uint32_t len;
    json_kind_t top; /* JSON_MISSING: the text is not JSON */
    bool has_keys;   /* the top object is not empty */
    json_value_t fields[FIELD_COUNT];
} command_t;

typedef struct {
    command_t *command;
    uint32_t offset;
    uint32_t depth;
    bool key_next;      /* in the top object, a key comes next */
    int32_t key_field;  /* the field the last key named */
    int32_t open_field; /* the field whose list or object is open */
} json_reader_t;

static bool is_digit(uint8_t byte)
{
    return (byte >= (uint8_t)'0') && (byte <= (uint8_t)'9');
}

static bool is_space(uint8_t byte)
{
    return (byte == (uint8_t)' ') || (byte == (uint8_t)'\t') ||
           (byte == (uint8_t)'\n') || (byte == (uint8_t)'\r');
}

static bool is_separator(uint8_t byte)
{
    return is_space(byte) || (byte == (uint8_t)',') ||
           (byte == (uint8_t)':');
}

static bool is_exponent(uint8_t byte)
{
    return (byte == (uint8_t)'e') || (byte == (uint8_t)'E');
}

static bool is_number_byte(uint8_t byte)
{
    return is_digit(byte) || is_exponent(byte) ||
           (byte == (uint8_t)'.') || (byte == (uint8_t)'+') ||
           (byte == (uint8_t)'-');
}

static bool is_container(json_kind_t kind)
{
    return (kind == JSON_LIST) || (kind == JSON_OBJECT);
}

/* null, true, false: every letter must be there. */
static bool read_word(json_reader_t *reader, const char *word)
{
    const command_t *command = reader->command;
    const uint32_t length = (uint32_t)strlen(word);
    bool same = (command->len - reader->offset) >= length;

    if (same) {
        same = strncmp((const char *)&command->text[reader->offset],
                       word, (size_t)length) == 0;
    }
    if (same) {
        reader->offset += length;
    }
    return same;
}

/* A string, both quotes included; an escape takes 2 or 6 bytes. */
static bool read_string(json_reader_t *reader)
{
    const command_t *command = reader->command;
    uint32_t offset = reader->offset + 1U;
    bool closed = false;

    while (!closed && (offset < command->len)) {
        const uint8_t byte = command->text[offset];

        if (byte == (uint8_t)'"') {
            closed = true;
        } else if ((byte == (uint8_t)'\\') &&
                   ((offset + 1U) < command->len) &&
                   (command->text[offset + 1U] == (uint8_t)'u')) {
            offset += (uint32_t)UNICODE_ESCAPE_BYTES;
        } else {
            offset += (byte == (uint8_t)'\\') ? 2U : 1U;
        }
    }
    reader->offset = closed ? (offset + 1U) : command->len;
    return closed && (offset < command->len);
}

/* A number: '-', digits, and for a real one a '.' or an exponent. */
static bool number_text_ok(const uint8_t *text, uint32_t len, bool real)
{
    uint32_t i = (text[0] == (uint8_t)'-') ? 1U : 0U;
    bool ok = (i < len) && is_digit(text[i]);

    for (; ok && !real && (i < len); i++) {
        ok = is_digit(text[i]);
    }
    if (ok && real) {
        ok = is_digit(text[len - 1U]);
    }
    return ok;
}

static bool read_number(json_reader_t *reader, json_value_t *token)
{
    const command_t *command = reader->command;
    uint32_t offset = reader->offset + 1U;
    bool real = false;

    while ((offset < command->len) &&
           is_number_byte(command->text[offset])) {
        real = real || is_exponent(command->text[offset]) ||
               (command->text[offset] == (uint8_t)'.');
        offset++;
    }
    token->kind = real ? JSON_FLOAT : JSON_INT;
    reader->offset = offset;
    return number_text_ok(&command->text[token->start],
                          offset - token->start, real);
}

static bool read_token(json_reader_t *reader, json_value_t *token)
{
    const uint8_t byte = reader->command->text[reader->offset];
    bool ok = true;

    token->start = reader->offset;
    if ((byte == (uint8_t)'{') || (byte == (uint8_t)'[')) {
        token->kind = (byte == (uint8_t)'{') ? JSON_OBJECT : JSON_LIST;
        reader->offset++;
    } else if ((byte == (uint8_t)'}') || (byte == (uint8_t)']')) {
        token->kind = JSON_CLOSE;
        reader->offset++;
    } else if (byte == (uint8_t)'"') {
        token->kind = JSON_STRING;
        ok = read_string(reader);
    } else if (byte == (uint8_t)'n') {
        token->kind = JSON_NULL;
        ok = read_word(reader, "null");
    } else if (byte == (uint8_t)'t') {
        token->kind = JSON_TRUE;
        ok = read_word(reader, "true");
    } else if (byte == (uint8_t)'f') {
        token->kind = JSON_FALSE;
        ok = read_word(reader, "false");
    } else if ((byte == (uint8_t)'-') || is_digit(byte)) {
        ok = read_number(reader, token);
    } else {
        ok = false;
    }
    token->end = reader->offset;
    return ok;
}

/* The number after \u; modjson.c does not check the hex digits. */
static uint32_t unicode_number(const uint8_t *digits)
{
    const uint8_t lower_case = 0x20U;
    uint32_t number = 0U;
    uint32_t i;

    for (i = 0U; i < (uint32_t)HEX_DIGITS; i++) {
        uint32_t digit =
            (uint32_t)(digits[i] | lower_case) - (uint32_t)'0';

        if (digit >= (uint32_t)DECIMAL) {
            digit -= (uint32_t)HEX_LETTER_GAP;
        }
        number = (number << (uint32_t)HEX_BITS) |
                 (digit & (uint32_t)HEX_MASK);
    }
    return number;
}

/* The UTF-8 bytes of one \u escape: one, two or three. */
static uint32_t unicode_bytes(uint32_t number, uint8_t *bytes)
{
    const uint32_t low_bits = (uint32_t)UTF8_LOW_BITS;
    const uint32_t follow = (uint32_t)UTF8_FOLLOW;
    const uint32_t shift = (uint32_t)UTF8_SHIFT;
    uint32_t count = 1U;

    if (number < (uint32_t)UTF8_TWO_BYTES) {
        bytes[0] = (uint8_t)number;
    } else if (number < (uint32_t)UTF8_THREE_BYTES) {
        bytes[0] =
            (uint8_t)((uint32_t)UTF8_LEAD_TWO | (number >> shift));
        bytes[1] = (uint8_t)(follow | (number & low_bits));
        count = 2U;
    } else {
        bytes[0] = (uint8_t)((uint32_t)UTF8_LEAD_THREE |
                             (number >> (shift + shift)));
        bytes[1] = (uint8_t)(follow | ((number >> shift) & low_bits));
        bytes[2] = (uint8_t)(follow | (number & low_bits));
        count = (uint32_t)UTF8_BYTES_MAX;
    }
    return count;
}

/* \b \f \n \r \t stand for control bytes; any other letter for
 * itself (\" \\ \/). */
static uint8_t escaped_byte(uint8_t letter)
{
    static const uint8_t letters[] = {'b', 'f', 'n', 'r', 't'};
    static const uint8_t bytes[] = {0x08U, 0x0CU, 0x0AU, 0x0DU, 0x09U};
    uint8_t byte = letter;
    uint32_t i;

    for (i = 0U; i < (uint32_t)sizeof(letters); i++) {
        if (letter == letters[i]) {
            byte = bytes[i];
        }
    }
    return byte;
}

/* One character of a string at *offset, as bytes; moves past it. */
static uint32_t next_piece(const uint8_t *text, uint32_t *offset,
                           uint8_t *piece)
{
    const uint32_t at = *offset;
    uint32_t count = 1U;

    piece[0] = text[at];
    if (text[at] != (uint8_t)'\\') {
        *offset = at + 1U;
    } else if (text[at + 1U] == (uint8_t)'u') {
        count = unicode_bytes(unicode_number(&text[at + 2U]), piece);
        *offset = at + (uint32_t)UNICODE_ESCAPE_BYTES;
    } else {
        piece[0] = escaped_byte(text[at + 1U]);
        *offset = at + 2U;
    }
    return count;
}

/* The text inside a string token, cut to cap - 1 bytes and ended
 * with a NUL. Answers its whole length. */
static uint32_t decode_string(const uint8_t *text,
                              const json_value_t *value, char *out,
                              uint32_t cap)
{
    const uint32_t end = value->end - 1U; /* the closing quote */
    uint32_t offset = value->start + 1U;
    uint32_t length = 0U;

    while (offset < end) {
        uint8_t piece[UTF8_BYTES_MAX] = {0U, 0U, 0U};
        const uint32_t count = next_piece(text, &offset, piece);
        uint32_t i;

        for (i = 0U; (i < count) && ((length + 1U) < cap); i++) {
            out[length] = (char)piece[i];
            length++;
        }
        length += count - i; /* the bytes that did not fit */
    }
    out[(length < cap) ? length : (cap - 1U)] = '\0';
    return length;
}

/* Which field a key names, else FIELD_NONE. */
static int32_t field_named(const command_t *command,
                           const json_value_t *key)
{
    static const char *const field_names[FIELD_COUNT] = {
        "cmd", "on", "n", "sec", "text"};
    char name[KEY_BYTES];
    const uint32_t length =
        decode_string(command->text, key, name, sizeof(name));
    int32_t found = FIELD_NONE;
    int32_t i;

    for (i = 0; i < (int32_t)FIELD_COUNT; i++) {
        if ((length == (uint32_t)strlen(field_names[i])) &&
            (strcmp(name, field_names[i]) == 0)) {
            found = i;
        }
    }
    return found;
}

/* A token inside the top object: a key, or the value of the key
 * before it (the last equal key wins). Only a string is a key. */
static bool take_member(json_reader_t *reader,
                        const json_value_t *token)
{
    command_t *command = reader->command;
    bool ok = true;

    if (reader->key_next) {
        ok = token->kind == JSON_STRING;
        reader->key_field =
            ok ? field_named(command, token) : FIELD_NONE;
        command->has_keys = true;
    } else if (reader->key_field != FIELD_NONE) {
        command->fields[reader->key_field] = *token;
        if (is_container(token->kind)) {
            reader->open_field = reader->key_field;
        }
    } else {
        /* a key the program does not read */
    }
    reader->key_next = !reader->key_next;
    return ok;
}

/* A ] or }: the innermost list or object ends here. */
static bool take_close(json_reader_t *reader, const json_value_t *token,
                       bool *done)
{
    command_t *command = reader->command;
    const bool ok = (reader->depth > 0U) &&
                    ((reader->depth > 1U) ||
                     (command->top != JSON_OBJECT) || reader->key_next);

    if (ok) {
        reader->depth--;
        if ((reader->depth == 1U) &&
            (reader->open_field != FIELD_NONE)) {
            command->fields[reader->open_field].end = token->end;
            reader->open_field = FIELD_NONE;
        }
        *done = reader->depth == 0U;
    }
    return ok;
}

static bool take_token(json_reader_t *reader, const json_value_t *token,
                       bool *done)
{
    command_t *command = reader->command;
    bool ok = true;

    if (token->kind == JSON_CLOSE) {
        ok = take_close(reader, token, done);
    } else if (command->top == JSON_MISSING) {
        command->top = token->kind;
        *done = !is_container(token->kind);
    } else if ((reader->depth == 1U) && (command->top == JSON_OBJECT)) {
        ok = take_member(reader, token);
    } else {
        /* inside a list, or nested deeper: only skipped over */
    }
    if (ok && is_container(token->kind)) {
        ok = reader->depth < (uint32_t)JSON_DEPTH_MAX;
        reader->depth++;
        reader->key_next = reader->key_next || (reader->depth == 1U);
    }
    return ok;
}

/* json.loads(raw.decode()): the kind of the top value and, for an
 * object, the fields the program reads. */
static void read_command(const uint8_t *text, uint32_t len,
                         command_t *command)
{
    json_reader_t reader = {command, 0U,         0U,
                            false,   FIELD_NONE, FIELD_NONE};
    json_value_t token = {JSON_MISSING, 0U, 0U};
    bool done = false;
    bool ok = true;
    int32_t i;

    command->text = text;
    command->len = len;
    command->top = JSON_MISSING;
    command->has_keys = false;
    for (i = 0; i < (int32_t)FIELD_COUNT; i++) {
        command->fields[i] = token;
    }
    while (ok && !done) {
        while ((reader.offset < len) &&
               is_separator(text[reader.offset])) {
            reader.offset++;
        }
        ok = (reader.offset < len) && read_token(&reader, &token) &&
             take_token(&reader, &token, &done);
    }
    while ((reader.offset < len) && is_space(text[reader.offset])) {
        reader.offset++;
    }
    if (!ok || (reader.offset != len)) {
        command->top = JSON_MISSING;
    }
}

/* Copies len bytes after out[length], as far as cap - 1 allows. */
static uint32_t copy_bytes(char *out, uint32_t cap, uint32_t length,
                           const uint8_t *bytes, uint32_t len)
{
    uint32_t used = length;
    uint32_t i;

    for (i = 0U; (i < len) && ((used + 1U) < cap); i++) {
        out[used] = (char)bytes[i];
        used++;
    }
    out[used] = '\0';
    return used;
}

/* str() of a field: a missing one is None (header). */
static void value_text(const command_t *command, field_t field,
                       char *out, uint32_t cap)
{
    static const char *const words[] = {"True", "False", "None"};
    const json_value_t *value = &command->fields[field];

    if (value->kind == JSON_STRING) {
        (void)decode_string(command->text, value, out, cap);
    } else if ((value->kind == JSON_TRUE) ||
               (value->kind == JSON_FALSE) ||
               (value->kind == JSON_NULL)) {
        (void)snprintf(
            out, cap, "%s",
            words[(int32_t)value->kind - (int32_t)JSON_TRUE]);
    } else if (value->kind == JSON_MISSING) {
        (void)snprintf(out, cap, "None");
    } else {
        (void)copy_bytes(out, cap, 0U, &command->text[value->start],
                         value->end - value->start);
    }
}

/* Is the field the string word? */
static bool value_is(const command_t *command, field_t field,
                     const char *word)
{
    char text[KEY_BYTES];
    const json_value_t *value = &command->fields[field];
    bool same = false;

    if (value->kind == JSON_STRING) {
        const uint32_t length =
            decode_string(command->text, value, text, sizeof(text));

        same = (length == (uint32_t)strlen(word)) &&
               (strcmp(text, word) == 0);
    }
    return same;
}

/* A number is zero when no digit before its exponent is. */
static bool number_is_zero(const uint8_t *text, uint32_t len)
{
    bool zero = true;
    uint32_t i;

    for (i = 0U; (i < len) && !is_exponent(text[i]); i++) {
        zero =
            zero && !(is_digit(text[i]) && (text[i] != (uint8_t)'0'));
    }
    return zero;
}

/* Is the field equal to 0? A missing "n" is 0, and so is false. */
static bool value_is_zero(const command_t *command, field_t field)
{
    const json_value_t *value = &command->fields[field];
    bool zero =
        (value->kind == JSON_MISSING) || (value->kind == JSON_FALSE);

    if ((value->kind == JSON_INT) || (value->kind == JSON_FLOAT)) {
        zero = number_is_zero(&command->text[value->start],
                              value->end - value->start);
    }
    return zero;
}

/* Python's truth of a field; a missing one is missing_truth. */
static bool value_truth(const command_t *command, field_t field,
                        bool missing_truth)
{
    const json_value_t *value = &command->fields[field];
    const uint8_t *text = &command->text[value->start];
    const uint32_t length = value->end - value->start;
    bool truth = missing_truth;

    if ((value->kind == JSON_INT) || (value->kind == JSON_FLOAT)) {
        truth = !number_is_zero(text, length);
    } else if (value->kind == JSON_STRING) {
        truth = length > 2U; /* more than the two quotes */
    } else if (is_container(value->kind)) {
        uint32_t i = 1U;

        while ((i < length) && is_separator(text[i])) {
            i++;
        }
        truth = (i < length) && (text[i] != (uint8_t)']') &&
                (text[i] != (uint8_t)'}');
    } else if (value->kind != JSON_MISSING) {
        truth = value->kind == JSON_TRUE;
    } else {
        /* missing: the default */
    }
    return truth;
}

/* The digits of a whole number, clamped to the int32_t range:
 * Python's int has no limit, and every use here is capped far below
 * that. */
static int32_t clamped_int(const uint8_t *text, uint32_t len)
{
    const bool negative = text[0] == (uint8_t)'-';
    const int64_t limit =
        negative ? -(int64_t)INT32_MIN : (int64_t)INT32_MAX;
    int64_t magnitude = 0;
    uint32_t i;

    for (i = negative ? 1U : 0U; i < len; i++) {
        magnitude =
            (magnitude * DECIMAL) + ((int64_t)text[i] - (int64_t)'0');
        magnitude = (magnitude > limit) ? limit : magnitude;
    }
    return (int32_t)(negative ? -magnitude : magnitude);
}

/* A whole number (not true or false) into *number. */
static bool int_value(const command_t *command, field_t field,
                      int32_t *number)
{
    const json_value_t *value = &command->fields[field];
    const bool whole = value->kind == JSON_INT;

    if (whole) {
        *number = clamped_int(&command->text[value->start],
                              value->end - value->start);
    }
    return whole;
}

/* text[:keep], counting UTF-8 characters. */
static void cut_characters(char *text, uint32_t keep)
{
    uint32_t characters = 0U;
    uint32_t i = 0U;

    while ((text[i] != '\0') &&
           ((characters < keep) ||
            (((uint32_t)(uint8_t)text[i] & (uint32_t)UTF8_TOP_BITS) ==
             (uint32_t)UTF8_FOLLOW))) {
        if (((uint32_t)(uint8_t)text[i] & (uint32_t)UTF8_TOP_BITS) !=
            (uint32_t)UTF8_FOLLOW) {
            characters++;
        }
        i++;
    }
    text[i] = '\0';
}

/* ---- 3) สมอง: decide on a command, touch nothing real ---- */

typedef enum {
    ACT_NONE,
    ACT_DENY,
    ACT_OFF,
    ACT_ON,
    ACT_BEEP,
    ACT_SAY
} action_t;

typedef struct {
    action_t action;
    int32_t seconds;
    char say[SAY_BYTES];
    char note[TEXT_BYTES]; /* "" shows nothing */
    uint32_t color;
} decision_t;

static void decide(decision_t *decision, action_t action,
                   uint32_t color, const char *note)
{
    decision->action = action;
    decision->color = color;
    (void)snprintf(decision->note, sizeof(decision->note), "%s", note);
}

/* Not a positive whole number: the default; too long: the ceiling.
 * true and false are not whole numbers in the MQTT contract (4),
 * though Python counts bool as int. */
static int32_t pump_seconds(const command_t *command)
{
    int32_t seconds = PUMP_DEFAULT_S; /* "sec" left out */
    const bool given = command->fields[FIELD_SEC].kind != JSON_MISSING;

    if (given &&
        (!int_value(command, FIELD_SEC, &seconds) || (seconds <= 0))) {
        seconds = FILL_A;
    }
    return (seconds < FILL_B) ? seconds : FILL_B;
}

/* Printable English letters only, as many as the marquee shows. */
static void ascii_only(const command_t *command, char *out,
                       uint32_t cap)
{
    char text[TEXT_BYTES];
    uint32_t length = 0U;
    uint32_t i;

    text[0] = '\0';
    if (command->fields[FIELD_TEXT].kind != JSON_MISSING) {
        value_text(command, FIELD_TEXT, text, sizeof(text));
    }
    for (i = 0U; (text[i] != '\0') && (length < (uint32_t)SAY_CHARS) &&
                 ((length + 1U) < cap);
         i++) {
        const uint32_t byte = (uint32_t)(uint8_t)text[i];

        if ((byte >= (uint32_t)ASCII_FIRST) &&
            (byte <= (uint32_t)ASCII_LAST)) {
            out[length] = text[i];
            length++;
        }
    }
    out[length] = '\0';
}

static void decide_text(const command_t *command, field_t field,
                        decision_t *decision, const char *lead,
                        uint32_t keep)
{
    char text[VALUE_TEXT_BYTES];

    value_text(command, field, text, sizeof(text));
    if (keep != 0U) {
        cut_characters(text, keep);
    }
    (void)snprintf(decision->note, sizeof(decision->note), "%s%s", lead,
                   text);
}

static void decide_pump(const command_t *command, int32_t tank,
                        decision_t *decision)
{
    if (!value_truth(command, FIELD_ON, true)) {
        decide(decision, ACT_OFF, COLOR_OK, "สั่งปิดปั๊ม");
    } else if (tank < FILL_C) {
        decide(decision, ACT_DENY, COLOR_BAD, "");
        (void)snprintf(decision->note, sizeof(decision->note),
                       "น้ำเหลือ %" PRId32 "%% ไม่ยอมเปิด", tank);
    } else {
        decision->seconds = pump_seconds(command);
        decide(decision, ACT_ON, COLOR_OK, "");
        (void)snprintf(decision->note, sizeof(decision->note),
                       "เปิดปั๊ม %" PRId32 " วิ", decision->seconds);
    }
}

static void decide_say(const command_t *command, decision_t *decision)
{
    ascii_only(command, decision->say, sizeof(decision->say));
    decide(decision, ACT_SAY, COLOR_INFO, "");
    (void)snprintf(decision->note, sizeof(decision->note), "ข้อความ: %s",
                   (decision->say[0] != '\0') ? decision->say
                                              : "ไม่มีอักษรอังกฤษ");
}

/* "cmd" left out, or "": nothing to do and nothing to say. */
static bool act_is_empty(const command_t *command)
{
    const json_value_t *act = &command->fields[FIELD_CMD];

    return (act->kind == JSON_MISSING) ||
           ((act->kind == JSON_STRING) &&
            ((act->end - act->start) == 2U));
}

/* One command decided: what to do, the seconds or the text, and the
 * note for the screen. Nothing real is touched here. */
static void handle_command(const uint8_t *raw, uint32_t len,
                           int32_t tank, decision_t *decision)
{
    command_t command;
    bool pump_word;

    read_command(raw, len, &command);
    decision->seconds = 0;
    decision->say[0] = '\0';
    pump_word = value_is(&command, FIELD_CMD, "led") ||
                value_is(&command, FIELD_CMD, "pump");
    if (command.top != JSON_OBJECT) { /* 5, null, [] are JSON too */
        decide(decision, ACT_DENY, COLOR_BAD, "อ่านคำสั่งไม่ได้");
    } else if (value_is(&command, FIELD_CMD, "led") &&
               !value_is_zero(&command, FIELD_N)) {
        decide(decision, ACT_DENY, COLOR_WARN, "");
        decide_text(&command, FIELD_N, decision, "ไม่มีปั๊มดวงที่ ", 0U);
    } else if (pump_word) {
        decide_pump(&command, tank, decision);
    } else if (value_is(&command, FIELD_CMD, "beep")) {
        decide(decision, ACT_BEEP, COLOR_INFO, "เจ้าของฟาร์มเรียก!");
    } else if (value_is(&command, FIELD_CMD, "say")) {
        decide_say(&command, decision);
    } else if (value_is(&command, FIELD_CMD, "ack")) { /* sf2_04's */
        decide(decision, ACT_NONE, COLOR_INFO, "ไม่มีแจ้งเตือน (sf2_04)");
    } else if (!act_is_empty(&command)) {
        decide(decision, ACT_DENY, COLOR_WARN, "");
        decide_text(&command, FIELD_CMD, decision, "ไม่รู้จัก ",
                    (uint32_t)ACT_CHARS);
    } else {
        decide(decision, ACT_NONE, COLOR_INFO, "");
    }
}

/* One self_test() case: a command, the tank, and the answer. */
typedef struct {
    const char *raw;
    int32_t tank;
    action_t action;
    int32_t seconds;
} pump_case_t;

/* handle_command() on 8 cases before the screen opens; true when all
 * are right. No network, no real pump. */
static bool self_test(void)
{
    static const pump_case_t cases[] = {
        {"{\"cmd\":\"pump\",\"on\":1,\"sec\":9999}", 80, ACT_ON, 30},
        {"{\"cmd\":\"pump\",\"on\":1}", 80, ACT_ON, 10},
        {"{\"cmd\":\"pump\",\"on\":1,\"sec\":-5}", 80, ACT_ON, 10},
        {"{\"cmd\":\"pump\",\"on\":1,\"sec\":\"20\"}", 80, ACT_ON, 10},
        {"{\"cmd\":\"pump\",\"on\":1,\"sec\":30}", 80, ACT_ON, 30},
        {"{\"cmd\":\"pump\",\"on\":1,\"sec\":5}", 5, ACT_DENY, 0},
        {"{\"cmd\":\"pump\",\"on\":1,\"sec\":5}", 10, ACT_ON, 5},
        {"{\"cmd\":\"pump\",\"on\":0}", 5, ACT_OFF, 0}};
    static const char *const action_names[] = {"",   "deny", "off",
                                               "on", "beep", "say"};
    const uint32_t count = (uint32_t)(sizeof(cases) / sizeof(cases[0]));
    decision_t decision;
    bool passed = true;
    uint32_t i;

    for (i = 0U; passed && (i < count); i++) {
        const pump_case_t *one = &cases[i];

        handle_command((const uint8_t *)one->raw,
                       (uint32_t)strlen(one->raw), one->tank,
                       &decision);
        passed = (decision.action == one->action) &&
                 (decision.seconds == one->seconds);
        if (!passed) {
            (void)printf("ยังไม่ถูก: %s ถัง %" PRId32
                         " %% ควรได้ %s %" PRId32 " แต่ได้ %s %" PRId32
                         "\n",
                         one->raw, one->tank, action_names[one->action],
                         one->seconds, action_names[decision.action],
                         decision.seconds);
        }
    }
    if (passed) {
        (void)printf("ผ่าน! ตรวจคำสั่งปั๊มถูกทั้ง 8 กรณี\n");
    }
    return passed;
}

/* ---- 4) เครือข่าย ---- */

typedef struct {
    char client_id[CLIENT_ID_BYTES]; /* USERNAME + "-pump", cut */
    char topic_cmd[NAME_BYTES];
    char topic[NAME_BYTES];
} names_t;

/* The newest message: too big for the 8 KB program stack, so at file
 * scope, zeroed by the loader and set again in main() (CLEAN_C.md C9,
 * deviation BENTO-MISRA-E03/E04). */
typedef struct {
    char topic[BENTO_MQTT_TOPIC_MAX];
    uint8_t payload[BENTO_MQTT_PAYLOAD_MAX];
    uint32_t payload_len;
} message_t;

extern message_t g_message;
message_t g_message;

/* The address is "0.0.0.0" until DHCP answers. */
static bool has_ip(void)
{
    uint32_t address = 0U;

    return (bento_wifi_ip(BENTO_WIFI_IF_ANY, &address) == BENTO_OK) &&
           (address != 0U);
}

/* *joined is the original's True or False; any other failure ends the
 * run, as an OSError there does. */
static bento_status_t join_wifi(bool *joined)
{
    bento_wifi_connect_params_t params;
    bool waiting;
    bento_status_t status;

    bento_wifi_connect_params_init(&params);
    params.ssid = WIFI_SSID;
    params.ssid_len = (uint32_t)strlen(WIFI_SSID);
    params.pass = WIFI_PASS;
    params.pass_len = (uint32_t)strlen(WIFI_PASS);
    params.flags = BENTO_WIFI_F_SAVE_CREDS; /* as the binding does */
    status = bento_wifi_connect_start(&params);
    waiting = status == BENTO_OK;
    while (waiting) {
        status = bento_wifi_connect_poll();
        waiting = status == BENTO_E_IN_PROGRESS;
        if (waiting) {
            status = pause_ms(WIFI_SLICE_MS);
            waiting = status == BENTO_OK;
        }
    }
    if (status == BENTO_E_CANCELLED) {
        (void)bento_wifi_connect_cancel(); /* answers BENTO_OK always */
    }
    *joined = (status == BENTO_OK) && has_ip();
    if ((status == BENTO_E_TIMEOUT) || (status == BENTO_E_FAILED) ||
        (status == BENTO_E_INVALID_ARGUMENT)) {
        status = BENTO_OK;
    }
    return status;
}

/* How the one mqtt.connect() ended. */
typedef enum {
    LINK_UP,
    LINK_UNREACHABLE, /* the original's None: no network or port */
    LINK_REFUSED      /* the original's False: the broker said no */
} link_t;

/* One mqtt.connect(), once: ten seconds without an answer is
 * LINK_UNREACHABLE; a wrong login (BENTO_E_PERMISSION), a refusal
 * (BENTO_E_FAILED) or a name the library will not take
 * (BENTO_E_INVALID_ARGUMENT) is LINK_REFUSED. Only a Stop or
 * BENTO_E_UNSUPPORTED (no MQTT in the Emulator, or USE_TLS true)
 * comes back as a status. */
static bento_status_t try_broker(const names_t *names, uint32_t *broker,
                                 link_t *link)
{
    bento_mqtt_config_t config;
    bool waiting;
    bento_status_t status;

    bento_mqtt_config_init(&config);
    config.host = BROKER;
    config.host_len = (uint32_t)strlen(BROKER);
    config.port = PORT;
    config.keepalive_s = (uint16_t)KEEPALIVE_S;
    config.client_id = names->client_id;
    config.client_id_len = (uint32_t)strlen(names->client_id);
    config.user = USERNAME;
    config.user_len = (uint32_t)strlen(USERNAME);
    config.pass = PASSWORD;
    config.pass_len = (uint32_t)strlen(PASSWORD);
    config.flags = USE_TLS ? BENTO_MQTT_F_TLS : 0U;
    *link = LINK_UNREACHABLE;
    status = bento_mqtt_open_start(&config, broker);
    waiting = status == BENTO_OK;
    while (waiting) {
        status = pause_ms(MQTT_SLICE_MS);
        if (status == BENTO_OK) {
            status = bento_mqtt_open_poll(*broker);
        }
        waiting = status == BENTO_E_IN_PROGRESS;
    }
    if (status == BENTO_OK) {
        *link = LINK_UP;
    } else if ((status == BENTO_E_PERMISSION) ||
               (status == BENTO_E_FAILED) ||
               (status == BENTO_E_INVALID_ARGUMENT)) {
        *link = LINK_REFUSED;
    } else {
        /* unreachable: the status below says what else to do */
    }
    if ((*link != LINK_UP) && (*broker != 0U)) {
        (void)bento_mqtt_close(*broker); /* frees it, whatever state */
        *broker = 0U;
    }
    return ((status == BENTO_E_CANCELLED) ||
            (status == BENTO_E_UNSUPPORTED))
               ? status
               : BENTO_OK;
}

/* mqtt.get_message(): the newest message waiting, if any. */
static bool take_newest(uint32_t broker, message_t *message)
{
    bento_mqtt_msg_t info;
    bool found = false;
    bool more = true;

    while (more) {
        bento_mqtt_msg_init(&info);
        more = bento_mqtt_poll(broker, &info, message->topic,
                               sizeof(message->topic), message->payload,
                               sizeof(message->payload)) == BENTO_OK;
        if (more) {
            message->payload_len = info.payload_len;
            found = true;
        }
    }
    return found;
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

/* A lost link makes publish() raise OSError; that is false here. A
 * refused message is not, as the original ignores publish()'s
 * answer. */
static bool send_report(uint32_t broker, const names_t *names,
                        int32_t n, int32_t soil, int32_t tank,
                        bool running)
{
    char payload[PAYLOAD_BYTES];

    (void)snprintf(payload, sizeof(payload),
                   "{\"id\": \"%s\", \"n\": %" PRId32
                   ", \"soil\": %" PRId32 ", \"tank\": %" PRId32
                   ", \"pump\": %d, \"sim\": \"soil tank\"}",
                   USERNAME, n, soil, tank, running ? 1 : 0);
    return bento_mqtt_publish(
               broker, names->topic, (uint32_t)strlen(names->topic),
               (const uint8_t *)payload, (uint32_t)strlen(payload), 0U,
               0U) != BENTO_E_SESSION;
}

/* ---- 5) หน้าจอ ---- */

typedef struct {
    bento_ui_t *ui;
    bento_ui_id_t title;
    bento_ui_id_t led;
    bento_ui_id_t pump;
    bento_ui_id_t arc;
    bento_ui_id_t soil;
    bento_ui_id_t tank_bar;
    bento_ui_id_t tank;
    bento_ui_id_t note;
    bento_ui_id_t link_led;
    bento_ui_id_t link_text;
} pump_screen_t;

static void show_note(const pump_screen_t *screen, const char *text,
                      uint32_t color)
{
    show_colored(screen->ui, screen->note, color, text);
}

static void show_link(const pump_screen_t *screen, bool linked)
{
    show_value(screen->ui, screen->link_led, linked ? 1 : 0);
    show_text(screen->ui, screen->link_text,
              linked ? "MQTT: เชื่อมต่อแล้ว" : "MQTT: ออฟไลน์");
}

static bento_status_t build_pump_card(pump_screen_t *screen)
{
    static const box_t card = {12, 44, 440, 290, 0U, 0, 0, 0};
    static const box_t led = {28, 80, 48, 48, COLOR_INFO, 0, 0, 0};
    static const spot_t pump = {90, 90, COLOR_DIM, 24};
    static const box_t arc = {290, 76, 150, 150, 0U, 0, PUMP_MAX_S, 0};
    static const spot_t soil = {28, 150, COLOR_TEXT, 20};
    bento_status_t status = add_card(
        screen->ui, &card, "ปั๊มน้ำ = ไฟสีฟ้า (คำสั่ง 0)", &screen->title);

    if (status == BENTO_OK) {
        status = add_box(screen->ui, UI_WIDGET_LED, &led, NULL,
                         &screen->led);
    }
    if (status == BENTO_OK) {
        status = add_label(screen->ui, &pump, "ปิด", &screen->pump);
    }
    if (status == BENTO_OK) {
        status = add_box(screen->ui, UI_WIDGET_ARC, &arc, NULL,
                         &screen->arc);
    }
    if (status == BENTO_OK) {
        (void)bento_ui_set_color(screen->ui, screen->arc, COLOR_OK);
        status = add_label(screen->ui, &soil, "ดิน (VR1) -- %",
                           &screen->soil);
    }
    return status;
}

static bento_status_t build_pump_help(const pump_screen_t *screen)
{
    static const spot_t ring = {290, 234, COLOR_DIM, 20};
    static const spot_t button = {28, 270, COLOR_WARN, 20};
    char text[TEXT_BYTES];
    bento_ui_id_t unused;
    bento_status_t status =
        add_label(screen->ui, &ring, "วงแหวน = วิที่เหลือ", &unused);

    if (status == BENTO_OK) {
        (void)snprintf(text, sizeof(text), "%s = หยุดฉุกเฉิน ไม่พึ่งเน็ต",
                       BUTTON_NAMES[0]);
        status = add_label(screen->ui, &button, text, &unused);
    }
    return status;
}

static bento_status_t build_tank_card(pump_screen_t *screen)
{
    static const box_t card = {462, 44, 318, 150, 0U, 0, 0, 0};
    static const box_t bar = {476, 86, 200, 24, 0U, 0, 0, 0};
    static const spot_t tank = {690, 82, COLOR_TEXT, 0};
    static const spot_t rule = {476, 130, COLOR_DIM, 20};
    char text[TEXT_BYTES];
    bento_ui_id_t unused;
    bento_status_t status =
        add_card(screen->ui, &card, "น้ำในถัง (VR4)", &unused);

    if (status == BENTO_OK) {
        status = add_box(screen->ui, UI_WIDGET_BAR, &bar, NULL,
                         &screen->tank_bar);
    }
    if (status == BENTO_OK) {
        status = add_label(screen->ui, &tank, "-- %", &screen->tank);
    }
    if (status == BENTO_OK) {
        (void)snprintf(text, sizeof(text),
                       "ต่ำกว่า %d%% ไม่เปิด / เปิดสูงสุด %d วิ", TANK_MIN,
                       PUMP_MAX_S);
        status = add_label(screen->ui, &rule, text, &unused);
    }
    return status;
}

/* The note line and the MQTT lamp, the same in every s2 program. */
static bento_status_t build_status(pump_screen_t *screen)
{
    static const spot_t note = {12, 352, COLOR_DIM, 20};
    static const box_t link_led = {586, 12, 18, 18, COLOR_OK, 0, 0, 0};
    static const spot_t link_text = {612, 10, COLOR_DIM, 20};
    bento_status_t status =
        add_label(screen->ui, &note, "ยังไม่มีคำสั่ง", &screen->note);

    if (status == BENTO_OK) {
        status = add_box(screen->ui, UI_WIDGET_LED, &link_led, NULL,
                         &screen->link_led);
    }
    if (status == BENTO_OK) {
        status = add_label(screen->ui, &link_text, "MQTT: ออฟไลน์",
                           &screen->link_text);
    }
    return status;
}

static bento_status_t build_screen(pump_screen_t *screen)
{
    static const spot_t heading = {12, 6, COLOR_TEXT, 24};
    bento_ui_id_t unused;
    bento_status_t status = bento_ui_screen_default(screen->ui);

    if (status == BENTO_OK) {
        status = pause_ms(SETTLE_MS);
    }
    if (status == BENTO_OK) {
        status =
            add_label(screen->ui, &heading, "ปั๊มน้ำสั่งจากที่ไกล", &unused);
    }
    if (status == BENTO_OK) {
        status = build_pump_card(screen);
    }
    if (status == BENTO_OK) {
        status = build_pump_help(screen);
    }
    if (status == BENTO_OK) {
        status = build_tank_card(screen);
    }
    if (status == BENTO_OK) {
        status = build_status(screen);
    }
    if (status == BENTO_OK) {
        refresh(screen->ui);
    }
    return status;
}

static void show_pump(const pump_screen_t *screen, int32_t seconds_left)
{
    char text[TEXT_BYTES];

    show_value(screen->ui, screen->led, (seconds_left != 0) ? 1 : 0);
    if (seconds_left != 0) {
        (void)snprintf(text, sizeof(text), "เปิด อีก %" PRId32 " วิ",
                       seconds_left);
        show_colored(screen->ui, screen->pump, COLOR_OK, text);
    } else {
        show_colored(screen->ui, screen->pump, COLOR_DIM, "ปิด");
    }
    show_value(screen->ui, screen->arc, seconds_left);
}

static void show_knobs(const pump_screen_t *screen, int32_t soil,
                       int32_t tank)
{
    char text[TEXT_BYTES];

    (void)snprintf(text, sizeof(text), "ดิน (VR1) %" PRId32 " %%", soil);
    show_text(screen->ui, screen->soil, text);
    show_value(screen->ui, screen->tank_bar, tank);
    (void)bento_ui_set_color(screen->ui, screen->tank_bar,
                             (tank >= TANK_MIN) ? COLOR_INFO
                                                : COLOR_BAD);
    (void)snprintf(text, sizeof(text), "%" PRId32 " %%", tank);
    show_text(screen->ui, screen->tank, text);
}

/* ---- 6) โปรแกรมหลัก ---- */

typedef struct {
    pump_screen_t screen;
    names_t names;
    uint32_t broker;
    board_led_t pump_led;
    button_t stop_button;
    int32_t got;
    int32_t reports;
    int32_t pump_ms; /* 0: the pump is off */
    uint32_t pump_start_ms;
    int32_t shown; /* the seconds on screen; -1 before the first */
    int32_t soil;
    int32_t tank;
} farm_t;

/* The polite end: the pump off first, always; then the
 * screen says why. */
static bento_status_t stop(farm_t *farm, const char *text,
                           uint32_t color)
{
    bento_status_t status;

    show_link(&farm->screen, false);
    status = set_led(&farm->pump_led, false);
    if (status == BENTO_OK) {
        status = matrix_off();
    }
    if (status == BENTO_OK) {
        show_note(&farm->screen, text, color);
        refresh(farm->screen.ui);
        status = BENTO_E_CANCELLED;
    }
    return status;
}

/* The original's USERNAME == USER_UNSET or PASSWORD == PASS_UNSET. */
static bool login_is_set(const char *user, const char *pass)
{
    return (strcmp(user, USER_UNSET) != 0) &&
           (strcmp(pass, PASS_UNSET) != 0);
}

/* BENTO_E_UNSUPPORTED has two causes: the BENTO Emulator has no MQTT
 * from C yet (every bento_mqtt_* call answers it there), and the C
 * library has no TLS (USE_TLS true). Say which on the screen and the
 * console, then go on as if the broker could not be reached, as the
 * original does. Any other status passes through. */
static bento_status_t emulator_gap(bento_ui_t *ui,
                                   bento_status_t status)
{
    static const char gap[] =
        "MQTT จาก C ยังไม่มีใน BENTO Emulator ให้รันบน Dev Kit หรือ Eva Kit";
    static const char tls_gap[] =
        "C ยังไม่มี TLS ตั้ง PORT เป็น 1884 กับ USE_TLS เป็น false";
    /* the Emulator does not wrap a label: the breaks are written in */
    static const char note[] = "MQTT จาก C\nยังไม่มีใน BENTO "
                               "Emulator\nให้รันบน Dev Kit หรือ Eva Kit";
    static const char tls_note[] =
        "C ยังไม่มี TLS\nตั้ง PORT เป็น 1884\nกับ USE_TLS เป็น false";
    static const box_t place = {466,        204, 310, 80,
                                COLOR_WARN, 0,   0,   20};
    bento_ui_id_t label;
    bento_status_t result = status;

    if (status == BENTO_E_UNSUPPORTED) {
        result = add_box(ui, UI_WIDGET_LABEL, &place,
                         USE_TLS ? tls_note : note, &label);
        refresh(ui);
        (void)printf(
            "%s / %s\n", USE_TLS ? tls_gap : gap,
            USE_TLS
                ? "the C library has no TLS yet: set PORT to 1884 and "
                  "USE_TLS to false."
                : "MQTT from C is not in the BENTO Emulator yet: run it "
                  "on a Dev Kit or Eva Kit.");
    }
    return result;
}

/* WiFi, an address, the broker, then the subscription; *problem
 * names the step that failed, "" when all passed. The broker is
 * tried once. */
static bento_status_t connect_farm(farm_t *farm, const char **problem)
{
    uint8_t granted_qos = 0U;
    bool passed = false;
    link_t link = LINK_UNREACHABLE;
    bento_status_t status;

    show_note(&farm->screen, "ต่อ WiFi... จอนิ่งได้", COLOR_WARN);
    refresh(farm->screen.ui); /* the note must be up before the wait */
    status = join_wifi(&passed);
    *problem = "ต่อ WiFi ไม่ได้";
    if ((status == BENTO_OK) && passed) {
        status = try_broker(&farm->names, &farm->broker, &link);
        status = emulator_gap(farm->screen.ui, status);
        passed = link == LINK_UP;
        *problem = (link == LINK_REFUSED)
                       ? "broker ปฏิเสธ: ตรวจชื่อผู้ใช้กับรหัสบนบัตร"
                       : "ต่อ broker ไม่ได้ ตรวจเน็ตกับพอร์ต";
    }
    if ((status == BENTO_OK) && passed) {
        passed = bento_mqtt_subscribe(
                     farm->broker, farm->names.topic_cmd,
                     (uint32_t)strlen(farm->names.topic_cmd), 0U,
                     &granted_qos) == BENTO_OK;
        *problem =
            "subscribe ไม่ผ่าน: topic ต้องอยู่ใต้ bento/<ชื่อผู้ใช้>/";
    }
    if (passed) {
        *problem = "";
    }
    return status;
}

static bento_status_t start_farm(farm_t *farm)
{
    const char *problem = "";
    char text[TEXT_BYTES];
    bento_status_t status;

    /* no volume control on this firmware: skipped, as hasattr() does */
    (void)bento_ui_sfx_volume_set(farm->screen.ui, SPEAKER);
    /* the rules first: a wrong one opens no screen and no network */
    status = self_test() ? BENTO_OK : BENTO_E_CANCELLED;
    if (status == BENTO_OK) {
        status = build_screen(&farm->screen);
    }
    if (status == BENTO_OK) {
        farm->pump_led = led_named("RGB_BLUE");
        status = bento_rgbmatrix_clear();
    }
    if ((status == BENTO_OK) && !login_is_set(USERNAME, PASSWORD)) {
        status = stop(farm, "แก้ USERNAME กับ PASSWORD ก่อน", COLOR_BAD);
    }
    if (status == BENTO_OK) {
        status = connect_farm(farm, &problem);
    }
    if ((status == BENTO_OK) && (problem[0] != '\0')) {
        status = stop(farm, problem, COLOR_BAD);
    }
    if (status == BENTO_OK) {
        show_link(&farm->screen, true);
        (void)snprintf(text, sizeof(text), "ฟัง %s",
                       farm->names.topic_cmd);
        show_note(&farm->screen, text, COLOR_OK);
    }
    return status;
}

/* SW5 works without the network. */
static bento_status_t emergency_stop(farm_t *farm)
{
    bento_status_t status = BENTO_OK;
    char text[TEXT_BYTES];

    if (pressed_now(&farm->stop_button) && (farm->pump_ms != 0)) {
        farm->pump_ms = 0;
        (void)snprintf(text, sizeof(text), "หยุดฉุกเฉิน %s",
                       BUTTON_NAMES[0]);
        show_note(&farm->screen, text, COLOR_BAD);
        status = beep(farm->screen.ui, TUNE_STOP);
    }
    return status;
}

/* The tune each decision plays after it is carried out. */
static bento_status_t beep_decision(bento_ui_t *ui, action_t action)
{
    bento_status_t status = BENTO_OK;

    if (action == ACT_DENY) {
        status = beep(ui, TUNE_BAD);
    } else if (action == ACT_OFF) {
        status = beep(ui, TUNE_STOP);
    } else if (action == ACT_ON) {
        status = beep(ui, TUNE_START);
    } else if (action == ACT_SAY) {
        status = beep(ui, TUNE_TAP);
    } else {
        /* no tune */
    }
    return status;
}

static bento_status_t act_on(farm_t *farm, uint32_t now_ms)
{
    decision_t decision;
    bento_status_t status = BENTO_OK;

    handle_command(g_message.payload, g_message.payload_len, farm->tank,
                   &decision);
    if (decision.action == ACT_OFF) {
        farm->pump_ms = 0;
    } else if (decision.action == ACT_ON) {
        farm->pump_ms = decision.seconds * MS_PER_S;
        farm->pump_start_ms = now_ms;
    } else if (decision.action == ACT_BEEP) {
        status = beep(farm->screen.ui, TUNE_HIT);
    } else if ((decision.action == ACT_SAY) &&
               (decision.say[0] != '\0') && (farm->pump_ms == 0)) {
        status = bento_rgbmatrix_scroll(
            decision.say, (uint32_t)strlen(decision.say),
            BENTO_RGBMATRIX_PURPLE, SCROLL_MS);
    } else {
        /* nothing to switch */
    }
    if (status == BENTO_OK) {
        status = beep_decision(farm->screen.ui, decision.action);
    }
    if ((status == BENTO_OK) && (decision.note[0] != '\0')) {
        show_note(&farm->screen, decision.note, decision.color);
    }
    return status;
}

/* get_message() never blocks and holds one message: ask each round. */
static bento_status_t take_command(farm_t *farm, uint32_t now_ms)
{
    char text[TEXT_BYTES];
    bento_status_t status = BENTO_OK;

    if (take_newest(farm->broker, &g_message)) {
        farm->got++;
        (void)snprintf(text, sizeof(text),
                       "ปั๊มน้ำ = ไฟสีฟ้า (คำสั่ง %" PRId32 ")", farm->got);
        show_text(farm->screen.ui, farm->screen.title, text);
        status = act_on(farm, now_ms);
    }
    return status;
}

/* The pump stops itself when its time is up or the tank runs dry. */
static bento_status_t pump_timeout(farm_t *farm, uint32_t now_ms,
                                   int32_t *left_ms)
{
    bento_status_t status = BENTO_OK;

    *left_ms = 0;
    if (farm->pump_ms != 0) {
        *left_ms = farm->pump_ms -
                   bento_time_ticks_diff(now_ms, farm->pump_start_ms);
    }
    if ((farm->pump_ms != 0) &&
        ((*left_ms <= 0) || (farm->tank < TANK_MIN))) {
        farm->pump_ms = 0;
        show_note(&farm->screen,
                  (*left_ms <= 0) ? "ครบเวลา ดับเอง" : "ถังแห้ง ดับเอง",
                  COLOR_INFO);
        status = beep(farm->screen.ui, TUNE_STOP);
    }
    return status;
}

/* Rounded up: a 10 s order counts from 10, not 11. */
static bento_status_t show_countdown(farm_t *farm, int32_t left_ms)
{
    const int32_t seconds_left =
        (farm->pump_ms != 0) ? ((left_ms + MS_PER_S - 1) / MS_PER_S)
                             : 0;
    bento_status_t status = BENTO_OK;

    if (seconds_left != farm->shown) {
        status = matrix_countdown(seconds_left, farm->shown);
        farm->shown = seconds_left;
        show_pump(&farm->screen, seconds_left);
    }
    return status;
}

static bento_status_t report_if_due(farm_t *farm, uint32_t now_ms,
                                    uint32_t *send_ms)
{
    bento_status_t status = BENTO_OK;

    if (bento_time_ticks_diff(now_ms, *send_ms) >= SEND_MS) {
        *send_ms = now_ms;
        farm->reports++;
        if (!send_report(farm->broker, &farm->names, farm->reports,
                         farm->soil, farm->tank, farm->pump_ms != 0)) {
            status = stop(farm, "สายหลุด", COLOR_BAD);
        }
    }
    return status;
}

static bento_status_t listen_once(farm_t *farm, uint32_t *send_ms)
{
    const uint32_t now_ms = bento_time_ticks_ms();
    int32_t left_ms = 0;
    bento_status_t status = emergency_stop(farm);

    if (status == BENTO_OK) {
        status = knob_percent(KNOB_SOIL, &farm->soil);
    }
    if (status == BENTO_OK) {
        status = knob_percent(KNOB_TANK, &farm->tank);
    }
    if (status == BENTO_OK) {
        status = take_command(farm, now_ms);
    }
    if (status == BENTO_OK) {
        status = pump_timeout(farm, now_ms, &left_ms);
    }
    if (status == BENTO_OK) {
        status = set_led(&farm->pump_led, farm->pump_ms != 0);
    }
    if (status == BENTO_OK) {
        status = show_countdown(farm, left_ms);
    }
    if (status == BENTO_OK) {
        show_knobs(&farm->screen, farm->soil, farm->tank);
        status = report_if_due(farm, now_ms, send_ms);
    }
    if ((status == BENTO_OK) && !link_is_up(farm->broker)) {
        status = stop(farm, "สายหลุด", COLOR_BAD);
    }
    if (status == BENTO_OK) {
        refresh(farm->screen.ui);
        status = wait_ms(POLL_MS, &farm->stop_button, 1U);
    }
    return status;
}

static bento_status_t listen(farm_t *farm)
{
    const uint32_t start_ms = bento_time_ticks_ms();
    uint32_t send_ms = start_ms;
    char text[TEXT_BYTES];
    bento_status_t status = BENTO_OK;

    while ((status == BENTO_OK) &&
           (bento_time_ticks_diff(bento_time_ticks_ms(), start_ms) <
            LISTEN_MS)) {
        status = listen_once(farm, &send_ms);
    }
    if (status == BENTO_OK) {
        (void)snprintf(text, sizeof(text),
                       "เลิกฟัง ได้รับ %" PRId32 " คำสั่ง", farm->got);
        status = stop(farm, text, COLOR_DIM);
    }
    return status;
}

int main(void)
{
    farm_t farm;
    bento_status_t status;

    (void)memset(&farm, 0, sizeof(farm));
    (void)memset(&g_message, 0, sizeof(g_message));
    farm.screen.ui = bento_runtime_get_ui();
    farm.shown = -1;
    farm.stop_button.index = 1U; /* SW5 */
    (void)snprintf(farm.names.client_id, sizeof(farm.names.client_id),
                   "%.*s%s", (int)CLIENT_NAME_CHARS, USERNAME,
                   CLIENT_SUFFIX);
    (void)snprintf(farm.names.topic_cmd, sizeof(farm.names.topic_cmd),
                   "bento/%s/cmd", USERNAME);
    (void)snprintf(farm.names.topic, sizeof(farm.names.topic),
                   "bento/%s/telemetry", USERNAME);
    status = start_farm(&farm);
    if (status == BENTO_OK) {
        status = listen(&farm);
    }
    if (farm.broker != 0U) { /* closed every time, even after Stop */
        (void)bento_mqtt_close(farm.broker); /* a refusal was ignored */
    }
    return (status == BENTO_E_CANCELLED) ? 0 : (int)status;
}
