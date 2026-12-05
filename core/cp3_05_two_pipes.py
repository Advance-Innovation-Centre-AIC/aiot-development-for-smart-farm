# cp3_05_two_pipes.py - หลักการ 3.5: ค่าเดียวกัน สองท่อ (ซองเปิด เทียบกับซองปิดผนึก TLS)
#
# หลักการ  : ท่อ 1 = mqtt ไปที่ BENTO Scene ในโน้ตบุ๊กของเราเอง ถ้าจับคู่บอร์ดแบบ Plain ข้อความวิ่งเป็นตัวอักษรตรง ๆ (ซองเปิด)
#            ใครอยู่บนทาง (WiFi เดียวกัน) อ่านได้ทุกตัว และปลอมตัวเป็น broker ได้ เราเปิด MQTT Explorer หรือดักสายบน
#            โน้ตบุ๊กของเราเองเพื่อดูว่าใบหน้าตาเป็นอย่างไร
#            ท่อ 2 = MQTT บน TLS พอร์ต 8886 ไปที่ broker.bentoedge.com ด้วยบัญชีจริงของเรา: เข้ารหัสทั้งทาง + บอร์ดตรวจบัตรของ broker
# ระวัง    : ท่อ 1 เปิดโล่ง ใช้กับข้อมูลที่แต่งขึ้นเท่านั้น ชื่อผู้ใช้กับรหัสผ่านของท่อ 1 (USER1 PASS1) เป็นของ Scene ของเรา ไม่ใช่ของ broker ห้องเรียน
#            Scene รับเฉพาะบอร์ดที่จับคู่แล้ว: กด Pair a board ใน Scene หรือคัดลอกค่าจากแผง Connect a board มาใส่ แล้วใช้ค่านั้น
#            ห้ามเอาชื่อผู้ใช้หรือรหัสผ่านจริงของ broker ห้องเรียนใส่ท่อ 1 บัญชีจริงไปทางท่อ 2 ท่อเดียว
# ลำดับ    : โมดูล mqtt ต่อได้ทีละการเชื่อมต่อ จึงเล่นทีละท่อ: ท่อ 1 นาน STAGE_MS แล้วตัดสาย จากนั้นท่อ 2 นาน STAGE_MS แล้วตัดสาย
#            ท่อ 2 ต้องเฟิร์มแวร์ Dev Kit 2.8.7 ขึ้นไป (tls=True ต้องเขียนเป็นคีย์เวิร์ด) ต่อครั้งเดียว ไม่ลองซ้ำ (ต่อถี่เกิน 15 ครั้งใน 1 นาที จะต่อไม่ได้ 5 นาที)
# ลองเล่น  : ไม่ตั้ง WiFi = เห็นใบที่ "จะ" วิ่งในแต่ละท่อ (ไม่ต้องมีเน็ต)
#            ตั้ง WiFi + SCENE_IP + USER1 PASS1 จาก Scene = ท่อ 1 ส่งจริงไป Scene ของเรา ดูด้วย MQTT Explorer บนเครื่องที่รัน Scene (เครื่องอื่นต้องจับคู่ใน Scene ก่อน) แล้ว subscribe # ถามว่า
#            "ถ้าเป็นรหัสผ่าน คนข้างโต๊ะเห็นไหม" · ตั้ง USERNAME + PASSWORD = ท่อ 2 ส่งจริงเข้า bento/<ชื่อผู้ใช้>/core/pipes
#            หมุน VR1 = เปลี่ยนค่าที่ส่ง
# หมายเหตุ : ท่อเข้ารหัสอีกทางคือ tesaiot.connect() ไปแพลตฟอร์ม TESAIoT (TLS พอร์ต 8883/8884 ตรวจตัวตนด้วยบัตรของอุปกรณ์) ไฟล์นี้ไม่ใช้
#            ลำดับอาร์กิวเมนต์ต่างกัน: mqtt.publish(หัวข้อ, ข้อความ) แต่ tesaiot.publish(ข้อความ) หัวข้อประกอบให้เอง
# ของบนบอร์ด: VR1 = ค่าที่ส่ง 0-100 % - ลำโพงดังตอนต่อติด ตอนพัง และตอนจบ
# ในฟาร์ม  : ค่าดินส่งแบบเปิดก็ได้ แต่คำสั่งเปิดปั๊มและรหัสอุปกรณ์ต้องไปท่อที่เข้ารหัสและตรวจตัวตนเสมอ
# บอร์ด    : TESAIoT Dev Kit (ท่อ 1 ต้อง 2.8.5 ขึ้นไป ท่อ 2 ต้อง 2.8.7 ขึ้นไป) หรือ Eva Kit (ท่อ 1 ต้อง 1.13.2 ขึ้นไป) และ BENTO Emulator (Emulator ต่อ broker ผ่าน WebSocket ไม่ได้ลองเส้นทาง TLS พอร์ต 8886 ของบอร์ดจริง)
# บัญชี    : ชื่อผู้ใช้ดูที่ broker.bentoedge.com/me รหัสผ่านใช้รหัสบนบัตรที่ผู้สอนแจก (ถ้าไม่ได้รับบัตร บัตรหาย หรือลืม ให้กด ขอรหัสผ่าน MQTT ใหม่ ที่ /me · ได้รหัสใหม่ แสดงครั้งเดียว รหัสเดิมใช้ไม่ได้ทันที) (ห้ามเก็บรหัสจริงลงไฟล์)

import json
import mqtt
import pots
import time
import ui
import wifi

# ---- 1) ตั้งค่า (แก้ได้) ----
WIFI_SSID = "<ชื่อ Hotspot ของกลุ่ม>"   # ไม่แก้ = ไม่ส่ง โชว์แค่ใบที่จะวิ่งในแต่ละท่อ
WIFI_PASS = "<รหัส Hotspot ของกลุ่ม>"   # อย่างน้อย 8 ตัว - อย่าส่งไฟล์ที่ใส่รหัสจริงให้ใคร
SEND_MS = 5000       # ส่งค่าทุกกี่ ms
STAGE_MS = 60000     # เล่นท่อละกี่ ms (ท่อ 1 แล้วท่อ 2)
SPEAKER = 40             # ความดังลำโพงรวม 0-100% (ใช้ได้กับ firmware 2.4.2 ขึ้นไป)
VOLUME = 25              # ความดังเสียง 0-127 (≈20%) ใช้กับทุกเสียงในไฟล์นี้

# ท่อ 1 (ซองเปิด): mqtt ไม่เข้ารหัส ไปที่ BENTO Scene ในโน้ตบุ๊กของเราเอง บน Hotspot เดียวกับบอร์ด
SCENE_IP = ""        # ใส่ IP ของโน้ตบุ๊กที่รัน BENTO Scene (ว่าง = ไม่ส่ง โชว์แค่ใบที่จะวิ่ง)
USE_TLS1 = True     # Scene 0.7.2 จับคู่บอร์ดแบบ TLS only เป็นค่าเริ่มต้น: ต้อง tls=True ไม่งั้น Scene เพิกถอนการจับคู่
#                    จับคู่แบบ Plain เท่านั้นจึงตั้ง False ได้ (ใช้ดูซองเปิดจริง) ต้องใช้พอร์ตแบบไม่เข้ารหัสของแผงด้วย
PORT1 = 8883         # พอร์ตที่แผง Connect a board ของ Scene แสดง (TLS ปกติ 8883 · Plain ปกติ 1883)
#                    ที่มา: Scene 0.7.2 broker.rs:424 พอร์ต TLS = tls_port หรือ พอร์ตปกติ + 7000 (1883 จึงได้ 8883)
# Scene รับเฉพาะบอร์ดที่จับคู่แล้ว: กด Pair a board ใน Scene หรือคัดลอกค่าจากแผง Connect a board ของ Scene มาใส่สองบรรทัดนี้
# (ไม่ใช่บัญชีของ broker ห้องเรียน และห้ามเอาบัญชีจริงมาใส่ตรงนี้)
USER1, PASS1 = "<ชื่อผู้ใช้จาก Scene>", "<รหัสจาก Scene>"
USER1_UNSET, PASS1_UNSET = "<ชื่อผู้ใช้จาก Scene>", "<รหัสจาก Scene>"   # ค่าเดิมที่ยังไม่แก้ (ใช้เช็ก)
CLIENT_ID1 = "pipe-demo"
TOPIC1 = "demo/core/pipes"

# ท่อ 2 (ซองปิดผนึก): mqtt บน TLS ไปที่ broker ห้องเรียน ด้วยบัญชีจริงของเรา
USERNAME = "<ชื่อผู้ใช้>"            # จากหน้า broker.bentoedge.com/me (พิมพ์เล็กทั้งหมด)
PASSWORD = "<รหัสผ่านบนบัตร>"         # รหัสบนบัตร (ไม่ได้บัตร กดขอรหัสใหม่ที่ /me) ห้ามเก็บรหัสจริงลงไฟล์ ก่อนส่งงานแก้กลับ
USER_UNSET, PASS_UNSET = "<ชื่อผู้ใช้>", "<รหัสผ่านบนบัตร>"   # ค่าเดิมที่ยังไม่แก้ (ใช้เช็ก)
BROKER = "broker.bentoedge.com"       # BENTO Edge Broker ของหลักสูตร ไม่ต้องแก้
PORT = 8886                           # พอร์ต TLS (เฟิร์มแวร์ Dev Kit 2.8.7 ขึ้นไป)
CLIENT_ID = (USERNAME + "-pipe")[:31]   # ไม่เกิน 31 ตัว
TOPIC = "bento/" + USERNAME + "/core/pipes"

COL_TEXT, COL_DIM = 0xE8EAED, 0x9AA3AF
COL_CARD = 0x171B22
COL_OK, COL_WARN, COL_BAD, COL_INFO = 0x30A46C, 0xF5A623, 0xE5484D, 0x4A9EFF


# ---- 2) ฮาร์ดแวร์ ----
# เสียงเตือนใช้ ui.tone เพราะปรับความดังได้ (ui.sfx ในเฟิร์มแวร์นี้ปรับความดังไม่ได้)
TUNES = {"tap": (76,), "start": (72, 79), "stop": (79, 72), "good": (72, 79, 84),
         "bad": (84, 76), "empty": (84, 76, 69), "hit": (88,)}


def beep(name):
    for n in TUNES[name]:
        ui.tone(n, ui.WAVE_SINE, VOLUME, 90)
        time.sleep_ms(100)


# ---- 3) สมอง (ตัดสินใจ) ไม่แตะฮาร์ดแวร์ ไม่แตะเน็ต ----
def build_body(ident, n):
    # ใบเดียวกันทั้งสองท่อ ต่างกันแค่ id: ท่อ 1 ใช้ชื่อของบอร์ดที่จับคู่กับ Scene ท่อ 2 ใช้ชื่อผู้ใช้จริง
    return json.dumps({"id": ident, "n": n, "soil": pots.read(0) * 100 // 4095})


def account_problem():
    # ยังไม่แก้บัญชี = ท่อ 2 ไม่ต่อ ไม่ส่งอะไรออกไปเลย
    if USERNAME == USER_UNSET or PASSWORD == PASS_UNSET:
        return "แก้ USERNAME กับ PASSWORD ก่อน"
    return ""


# ---- 4) เครือข่าย ----
def connect_wifi(w):
    show(w, "note", "ต่อ WiFi... จอนิ่งได้", COL_WARN)    # ป้ายต้องขึ้นจอก่อนบรรทัดที่บล็อก
    if not wifi.connect(WIFI_SSID, WIFI_PASS) or wifi.ip() == "0.0.0.0":
        return "ต่อ WiFi ไม่ได้"
    return ""


def connect_open():
    # ท่อ 1: ต่อ Scene ของเราครั้งเดียว (ชื่อผู้ใช้กับรหัสของบอร์ดที่จับคู่กับ Scene)
    try:
        linked = mqtt.connect(SCENE_IP, PORT1, tls=USE_TLS1, client_id=CLIENT_ID1,
                              username=USER1, password=PASS1, keepalive=60)
    except OSError:
        return "ต่อ Scene ไม่ได้ ตรวจ SCENE_IP กับ WiFi"
    return "" if linked else "Scene ไม่รับ ตรวจ USER1 PASS1 กับการจับคู่ใน Scene"


def connect_sealed():
    # ท่อ 2: ต่อ broker ห้องเรียนครั้งเดียว (ต่อถี่เกิน 15 ครั้งใน 1 นาที จะต่อไม่ได้ 5 นาที)
    try:
        linked = mqtt.connect(BROKER, PORT, tls=True, client_id=CLIENT_ID,
                              username=USERNAME, password=PASSWORD, keepalive=60)
    except OSError:
        return "ต่อ broker ไม่ได้ ตรวจเน็ตกับพอร์ต 8886"
    return "" if linked else "broker ปฏิเสธ: ตรวจชื่อผู้ใช้กับรหัสบนบัตร"


# ---- 5) หน้าจอ ----
def card(x, y, w, h, title):
    # การ์ด = กล่องพื้นเข้มขอบเทา + หัวเรื่องสีฟ้า
    ui.Panel(x=x, y=y, w=w, h=h, color=COL_CARD, min=COL_DIM, max=12, value=1)
    ui.Label(title, x=x + 12, y=y + 6, color=COL_INFO, value=20)


def build_screen():
    ui.screen()
    time.sleep_ms(200)
    ui.Label("ค่าเดียวกัน สองท่อ", x=12, y=6, color=COL_TEXT, value=24)
    ui.Label("MQTT", x=380, y=12, color=COL_DIM, value=16)
    led = ui.Led(x=430, y=12, w=20, h=20, color=COL_OK, value=0)
    link = ui.Label("ออฟไลน์", x=458, y=12, color=COL_DIM, value=20)
    w = {"led": led, "link": link}
    card(12, 44, 380, 294, "ท่อ 1: Scene ของเรา")
    ui.Label("ไม่เข้ารหัส: ใครก็อ่านได้" if not USE_TLS1 else "TLS ตามที่ Scene ตั้ง (ซองเปิด = จับคู่ Plain)", x=28, y=76, color=COL_BAD)
    ui.Label("ใบที่วิ่งในสาย (ตัวอักษรตรง ๆ):", x=28, y=116, color=COL_DIM, value=20)
    w["p1"] = ui.Label(" ", x=28, y=144, color=COL_TEXT, value=16)
    w["s1"] = ui.Label(" ", x=28, y=290, color=COL_DIM, value=16)
    card(402, 44, 378, 294, "ท่อ 2: ซองปิดผนึก (TLS 8886)")
    ui.Label("เข้ารหัส + ตรวจบัตร broker", x=418, y=76, color=COL_OK, value=20)
    ui.Label("ใบที่ส่ง (ออกสายเป็นไบต์มั่ว ๆ):", x=418, y=116, color=COL_DIM, value=20)
    w["p2"] = ui.Label(" ", x=418, y=144, color=COL_TEXT, value=16)
    w["s2"] = ui.Label(" ", x=418, y=290, color=COL_DIM, value=16)
    w["note"] = ui.Label("หมุน VR1 = ค่าที่ส่ง", x=12, y=352, color=COL_DIM, value=20)
    ui.poll()
    return w


def show(w, key, text, col):
    # เปลี่ยนป้ายหนึ่งป้าย (สี + ข้อความ) แล้วส่งขึ้นจอ เรียกเฉพาะตอนมีเหตุการณ์
    w[key].color(col)
    w[key].text(text)
    ui.poll()


def show_link(w, online):
    # ไฟ MQTT: ติด = ต่อ broker อยู่ · หรี่ = ออฟไลน์
    w["led"].value(1 if online else 0)
    show(w, "link", "เชื่อมต่อแล้ว" if online else "ออฟไลน์", COL_OK if online else COL_DIM)


# ---- 6) โปรแกรมหลัก ----
def preview(w, k, ident, reason):
    # ท่อที่ไม่ได้ส่งจริง: โชว์ใบที่ "จะ" วิ่ง กับเหตุผลที่ไม่ส่ง
    w["p" + k].text(build_body(ident, 1))
    show(w, "s" + k, reason, COL_WARN)


def run_stage(w, k, topic, ident):
    # ส่งใบเดียวกันทุก SEND_MS นาน STAGE_MS คืน "" ถ้าครบเวลา หรือเหตุผลที่หยุด (k = "1" หรือ "2")
    n = sent = 0
    t0 = t_send = time.ticks_ms()
    while time.ticks_diff(time.ticks_ms(), t0) < STAGE_MS:
        if not mqtt.is_connected():                   # สายหลุดระหว่างรอบ: บอกบนจอ แล้วเลิกท่อนี้
            return "สายหลุด"
        now = time.ticks_ms()
        if n == 0 or time.ticks_diff(now, t_send) >= SEND_MS:     # ใบแรกออกทันที
            t_send, n = now, n + 1
            body = build_body(ident, n)
            w["p" + k].text(body)
            try:
                if mqtt.publish(topic, body):
                    sent += 1
                    w["s" + k].text("ส่งแล้ว %d ใบ" % sent)
            except OSError:                           # สายหลุด: publish โยน OSError
                return "สายหลุด"
            ui.poll()
        time.sleep_ms(100)
    return ""


def play(w, k, topic, ident, connect):
    # ต่อทีละท่อ: ต่อ -> ส่ง -> ตัดสายเสมอ (mqtt มีการเชื่อมต่อเดียวในหนึ่งเวลา)
    problem = connect()
    if problem:
        show(w, "s" + k, problem, COL_BAD)
        beep("bad")
        return
    show_link(w, True)
    show(w, "s" + k, topic, COL_OK)
    beep("start")
    try:
        problem = run_stage(w, k, topic, ident)
    finally:
        mqtt.disconnect()                             # หยุดกลางทางก็ตัดสายให้เรียบร้อย
        show_link(w, False)
    if problem:
        show(w, "s" + k, problem, COL_BAD)
        beep("bad")


def main():
    if hasattr(ui, "volume"):    # บอร์ดที่ยังเป็น 2.4.1 ข้ามบรรทัดนี้
        ui.volume(SPEAKER)
    w = build_screen()
    problem = "ยังไม่ตั้ง WiFi: ไม่ส่ง" if WIFI_SSID[0] == "<" else connect_wifi(w)
    p1 = problem or ("SCENE_IP ว่าง: ไม่ส่ง" if not SCENE_IP else
                     "ยังไม่ใส่ USER1 PASS1 จาก Scene: ไม่ส่ง" if (USER1 == USER1_UNSET or PASS1 == PASS1_UNSET) else "")
    p2 = problem or account_problem()
    if p1:
        preview(w, "1", USER1, p1)
    else:
        play(w, "1", TOPIC1, USER1, connect_open)     # ซองเปิด ก่อน
    if p2:
        preview(w, "2", USERNAME, p2)
    else:
        play(w, "2", TOPIC, USERNAME, connect_sealed)   # แล้วซองปิดผนึก
    show(w, "note", "จบรอบแล้ว - กด Program to Device อีกครั้งเพื่อเล่นใหม่", COL_WARN)
    beep("good")


main()

# ----- ตาคุณ แก้แล้วรันใหม่ -----
# 1) เดาก่อนรัน: ใบในท่อ 1 ยาวกี่ตัวอักษร ถ้าใส่ "pin": "1234" เพิ่มเข้าไป ใครบ้างที่อ่านเห็น
# 2) เทียบสองท่อ: ใบเดียวกัน ท่อ 1 อ่านได้ทุกตัวอักษร ท่อ 2 ออกจากบอร์ดเป็นอะไร และทำไมชื่อผู้ใช้จริงของเราไปทางท่อ 2 เท่านั้น
# 3) ท่อ 2 ตรวจบัตรของ broker ถ้าไม่ตรวจ (เข้ารหัสอย่างเดียว) จะโดนหลอกแบบไหนได้บ้าง
