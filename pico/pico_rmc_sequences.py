# Samsung BD-JM51 - Pico W web remote
# MicroPython, Raspberry Pi Pico W
#
# GP27 -> RMC signal (3.3V maximum)
# VBUS -> regulated Blu-ray 5V (see notes on power)
# GND  -> Blu-ray GND
#
# Protocol: Samsung36, decoded from community captures of the AK59-00149A
# remote and sibling Samsung BD remotes (they share one code table).
# Frame: 4.5 ms lead mark + 4.5 ms space, 16 address bits (bytes 0x20, 0x00),
# 4.5 ms separator, 4-bit prefix (always 7), 8-bit command, inverse command.
# Confirmed on a BD-JM51: eject and REPEAT. Other keys from shared table.
# Added DVD region test macros: one HTTP request, locally timed frames.

import network
import socket
import time
import machine
from machine import Pin

# Put your Wi-Fi details in wifi_secrets.py on the Pico (see template).
try:
    from wifi_secrets import SSID, PASSWORD
except ImportError:
    SSID = "YOUR_WIFI_SSID"
    PASSWORD = "YOUR_WIFI_PASSWORD"

# ---------------------------------------------------------------- settings

# Name the router shows for this device (DHCP hostname).
HOSTNAME = "bluray"

# Optional fixed address, e.g.
#   ("192.168.1.50", "255.255.255.0", "192.168.1.1", "192.168.1.1")
# = (ip, netmask, gateway, dns). None = use DHCP. A DHCP reservation in the
# router is usually the more reliable way to get a fixed address.
STATIC_IP = None

# Long interrupt-disabled windows can starve the Pico W's Wi-Fi driver.
# Leave False unless frames come out visibly corrupted.
LOCK_IRQ = False

# Reboots the Pico automatically if the main loop stalls for 8 seconds.
# Set to False while editing over USB/Thonny.
USE_WATCHDOG = True

# Real remote repeats frames roughly 55-60 ms apart.
FRAME_GAP_MS = 55  # standard button/macro gap; hold tester selects separately

# ---------------------------------------------------------------- hardware

DEVICE = 0x2000          # address bytes 0x20, 0x00
ir = Pin(27, Pin.OPEN_DRAIN, value=1)

try:
    led = Pin("LED", Pin.OUT)
except Exception:
    led = None


def led_set(value):
    if led:
        led.value(value)


# Samsung36 timing, microseconds
LEAD_MARK = 4500
LEAD_SPACE = 4500
BIT_MARK = 500
ZERO_SPACE = 500
ONE_SPACE = 1500
SEPARATOR = 4500

# 12-bit codes: 0x7 prefix nibble + 8-bit command byte.
CODES = {
    "power": 0x700,
    "eject": 0x701,       # confirmed on BD-JM51
    "n1": 0x702, "n2": 0x703, "n3": 0x704,
    "n4": 0x705, "n5": 0x706, "n6": 0x707,
    "n7": 0x708, "n8": 0x709, "n9": 0x70A,
    "n0": 0x70B,
    "prev": 0x70D,        # previous chapter
    "next": 0x711,        # next chapter
    "rewind": 0x712,
    "stop": 0x713,
    "play": 0x714,
    "forward": 0x715,
    "home": 0x716,        # "Home" / "Menu"
    "back": 0x717,        # "Return"
    "up": 0x718,
    "down": 0x719,
    "right": 0x71A,
    "left": 0x71B,
    "ok": 0x71C,
    "discmenu": 0x71D,
    "info": 0x71E,
    "popup": 0x720,       # Popup / Title menu
    "red": 0x721,
    "green": 0x722,
    "yellow": 0x723,
    "blue": 0x724,
    "audio": 0x725,
    "subtitle": 0x726,
    "exit": 0x72B,
    "repeat": 0x727,     # Samsung36 REPEAT: previously tested on this player
    "pause": 0x732,
    "smarthub": 0x738,
    "tools": 0x73A,
    "search": 0x73D,
    "netflix": 0x73E,
}


def gpio_status():
    ir.value(1)
    time.sleep_ms(5)
    return ir.value()


def send_frame(command, device=None):
    if device is None:
        device = DEVICE
    if not 0 <= device <= 65535:
        raise ValueError("Device address must be 0..FFFF")
    if command < 0 or command > 0xFFF:
        raise ValueError("Invalid 12-bit code")

    def mark(us):
        ir.value(0)
        time.sleep_us(us)

    def space(us):
        ir.value(1)
        time.sleep_us(us)

    def bit(value):
        mark(BIT_MARK)
        space(ONE_SPACE if value else ZERO_SPACE)

    def bits(value, count):
        for i in range(count):
            bit((value >> i) & 1)

    state = machine.disable_irq() if LOCK_IRQ else None

    try:
        mark(LEAD_MARK)
        space(LEAD_SPACE)

        # 16-bit address, LSB first per byte
        bits(device >> 8, 8)
        bits(device & 0xFF, 8)

        # separator, then prefix nibble
        mark(BIT_MARK)
        space(SEPARATOR)
        bits(command >> 8, 4)

        # command byte and its inverse
        bits(command & 0xFF, 8)
        bits((~command) & 0xFF, 8)

        mark(BIT_MARK)
    finally:
        ir.value(1)
        if state is not None:
            machine.enable_irq(state)


# ----------------------------------------------------- controlled DISPLAY hold
# Firmware 1017.1 links key event 0xAF00F ("display") to a >5 s
# repeat-event timer, which posts HM_SS_VER_TIMER_MSG / SS version dialog.
# The shared Samsung36 remote table calls 0x71E "info"; THIS mapping to
# the player's internal DISPLAY key is a test hypothesis, not yet confirmed.
def test_display_hold(gap_ms=55):
    # Measure whether a shorter full-frame interval is recognized as one hold.
    # All tests transmit the SAME candidate INFO command, never reset keys.
    if gap_ms not in (55, 35, 15):
        raise ValueError("Gap must be 55, 35, or 15 milliseconds")
    command = CODES["info"]  # 0x71E; internal event mapping is still unknown.
    hold_ms = 6300
    start = time.ticks_ms()
    frames = 0
    led_set(0)
    try:
        while time.ticks_diff(time.ticks_ms(), start) < hold_ms:
            send_frame(command)
            frames += 1
            # The HTTP loop cannot feed the watchdog during a blocking call;
            # safely feed it here so the Pico does not reboot mid-transmission.
            if wdt:
                wdt.feed()
            time.sleep_ms(gap_ms)
    finally:
        ir.value(1)  # release open-drain RMC signal
        led_set(1)
    elapsed = time.ticks_diff(time.ticks_ms(), start)
    return ("Sent INFO candidate (Samsung36 0x%03X) x%d over %d ms, "
            "%d ms gap between full frames. This only confirms transmission; "
            "the player's 0x105 hold event has NOT been verified."
            % (command, frames, elapsed, gap_ms))



# ------------------------------------------------------- programmable RMC lab
# All routines exposed in the web UI are independent of a future Pico reload.
# 0x9f003 and 0xaf00f are INTERNAL Linux-side key-event IDs, NOT Samsung36 codes.
# Samsung36 RMC test codes are 12-bit (e.g., 0x71E); device is a 16-bit address.

def lab_wait(milliseconds):
    if not (0 <= milliseconds <= 15000):
        raise ValueError("Delay out of range")
    while milliseconds > 0:
        chunk = min(milliseconds, 200)
        time.sleep_ms(chunk)
        milliseconds -= chunk
        if wdt:
            wdt.feed()


def lab_hold(code, duration_ms, gap_ms, device=DEVICE):
    if not (0 <= code <= 0xfff and 0 <= device <= 0xffff):
        raise ValueError("Invalid command or device")
    if not (100 <= duration_ms <= 15000 and 0 <= gap_ms <= 250):
        raise ValueError("Hold duration 100..15000ms; gap 0..250ms")
    start=time.ticks_ms()
    frames=0
    led_set(0)
    try:
        while time.ticks_diff(time.ticks_ms(),start) < duration_ms:
            send_frame(code, device)
            frames += 1
            if wdt:
                wdt.feed()
            if gap_ms:
                time.sleep_ms(gap_ms)
    finally:
        ir.value(1)
        led_set(1)
    elapsed=time.ticks_diff(time.ticks_ms(),start)
    return 'ADDR %04X, CMD %03X, %d full frames, %d ms elapsed, %d ms interframe gap' % (device, code, frames, elapsed, gap_ms)


def lab_run(plan):
    # Syntax: seq8593,w1000,khome,x71e,hinfo-6300-15,h71e-5000-0
    # Each request executes once, in order. No arbitrary Python/eval commands.
    if not (1 <= len(plan) <= 450):
        raise ValueError('Lab plan must contain 1..450 characters')
    tokens=plan.lower().split(',')
    if len(tokens)>35:
        raise ValueError('Too many steps')
    log=[]
    start=time.ticks_ms()
    for index,raw in enumerate(tokens):
        token=raw.strip()
        if not token:
            raise ValueError('Empty step')
        if token.startswith('seq'):
            seq=token[3:]
            if seq not in SECRET_BY_CODE:
                raise ValueError('Unknown secret sequence %s' % seq)
            result=send_secret_macro(seq,150,0,1)
        elif token.startswith('w') and token[1:].isdigit():
            pause=int(token[1:])
            lab_wait(pause)
            result='Pause %d ms' % pause
        elif token.startswith('k') and token[1:] in CODES:
            code=CODES[token[1:]]
            send_frame(code)
            if wdt: wdt.feed()
            result='Key %s -> %03X' % (token[1:],code)
        elif token.startswith('x') and len(token)<=4:
            code=int(token[1:],16)
            send_frame(code)
            if wdt: wdt.feed()
            result='Raw key %03X' % code
        elif token.startswith('h'):
            parts=token[1:].split('-')
            if len(parts)!=3:
                raise ValueError('Use hKEY-DURATION-GAP (e.g., hinfo-6300-15)')
            key,dur,gap=parts
            if key in CODES:
                code=CODES[key]
            else:
                code=int(key,16)
            result='Hold '+lab_hold(code,int(dur),int(gap))
        else:
            raise ValueError('Unknown lab command %s' % token)
        log.append('%02d. %s' % (index+1,result))
        if wdt: wdt.feed()
        if time.ticks_diff(time.ticks_ms(),start)>80000:
            log.append('Stopping after 80 seconds of operations')
            break
    log.append('TOTAL %d ms; Pico cannot confirm player-side actions' % time.ticks_diff(time.ticks_ms(),start))
    return '\n'.join(log)

# ----------------------------------------------------- DVD region test macros
# Community-reported Samsung DVD (not Blu-ray) unlock sequences.
# The five-digit code normally corresponds to the CURRENT DVD region.
# No effect is guaranteed on BD-JM51 / firmware 1012.0.
DVD_REGION_CODES = {
    "1": "29334",
    "2": "57538",
    "3": "56732",
    "4": "76884",
    "5": "53814",
    "6": "24462",
}

# Gap from END of one complete Samsung36 frame to start of next frame.
# A single browser request launches the entire macro on the Pico.
MACRO_GAPS_MS = {"fast": 8, "short": 20, "normal": 55,
                 "human150": 150, "human300": 300,
                 "human500": 500, "human800": 800}


def send_region_macro(region, speed, repeat_frames):
    if region not in DVD_REGION_CODES:
        raise ValueError("Select a valid CURRENT DVD region")
    if speed not in MACRO_GAPS_MS:
        raise ValueError("Invalid timing selection")
    if repeat_frames not in (1, 2):
        raise ValueError("Invalid REPEAT frame count")

    sequence = ["repeat"] * repeat_frames
    sequence.extend("n" + d for d in DVD_REGION_CODES[region])
    gap = MACRO_GAPS_MS[speed]

    led_set(0)
    try:
        start_ms = time.ticks_ms()
        for i, key in enumerate(sequence):
            send_frame(CODES[key])
            if i + 1 < len(sequence) and gap:
                time.sleep_ms(gap)
        elapsed = time.ticks_diff(time.ticks_ms(), start_ms)
    finally:
        ir.value(1)
        led_set(1)

    return ("DVD R%s | REPEAT x%d + %s | %s: %d ms gaps | "
            "%d frames in %d ms. Look for region indicator; "
            "press Set 9 separately only if it appears."
            % (region, repeat_frames, DVD_REGION_CODES[region],
               speed, gap, len(sequence), elapsed))



# -------------------------------------------------- hidden sequence test macros
# Extracted from bdpprog in firmware 1017.1; player runs 1012.0.
# The descriptors are provisional; commands can have side effects.
# The "risk" flag requires explicit approval in both UI and route.
SECRET_SEQUENCES = (
    ("8520", "Software information", False),
    ("8047", "Miscellaneous application resume", False),
    ("8593", "Enable automatic CLI", True),
    ("88377", "Usage / operating time", False),
    ("53257", "Usage time display", False),
    ("48273", "Dealer lock / NAND state", True),
    ("537878", "Unknown service action 0x10", True),
    ("235878", "Unknown service action 0x15", True),
    ("698378", "Online-update server", True),
    ("44636", "Checksum information", False),
    ("78713", "Unknown service action 0x44", True),
    ("78816", "Unknown service action 0x45", True),
    ("57538", "DVD region 2 handler", True),
    ("56732", "DVD region 3 handler", True),
    ("76884", "DVD region 4 handler", True),
    ("53814", "DVD region 5 handler", True),
    ("24462", "DVD region 6 handler", True),
    ("40486", "Display ESN", False),
    ("40484", "Display Wi-Fi region", False),
    ("712623", "Watchdog status", False),
    ("8135", "Country information", False),
    ("8136", "App country / GeoIP", False),
    ("8137", "Bluetooth debug flag", True),
    ("71572", "Firmware-updater path", True),
    ("8571", "Enable remote recording", True),
    ("8572", "Disable remote recording", True),
    ("8573", "Automatic remote-key test", True),
    ("8803", "Factory-mode auto-script", True),
    ("58910001", "Set parameter to 70", True),
    ("58910002", "Set parameter to 85", True),
    ("58910003", "Set parameter to 90", True),
    ("58910004", "Set parameter to 100", True),
    ("4410", "KPI server configuration", True),
)

SECRET_BY_CODE = {entry[0]: entry for entry in SECRET_SEQUENCES}

# Installed BD-JM51 RMC applications (not factory secret commands).
APP_SEQUENCES = {
    "6666": "Summon DOOM", "6667": "Exit DOOM", "6668": "DOOM status",
    "9911": "Diagnostics", "9912": "Native test", "9913": "Start worker",
    "9914": "Stop worker", "9915": "Worker status",
    "8047": "Misc screen", "8593": "Enable AutoScript CLI",
}
APP_GAP_MS = 600
APP_FRAMES = 1


def send_app_macro(sequence, gap_ms=APP_GAP_MS, frames=APP_FRAMES):
    # One request, exactly four logical digits; no automatic retry.
    if len(sequence) != 4 or any(d not in "0123456789" for d in sequence):
        raise ValueError("Enter exactly four ASCII digits")
    if not 300 <= gap_ms <= 1200 or frames not in (1, 2):
        raise ValueError("Gap 300..1200 ms; frames 1 or 2")
    start = time.ticks_ms()
    led_set(0)
    try:
        # Let any preceding remote press finish before starting.
        lab_wait(700)
        for i, digit in enumerate(sequence):
            for j in range(frames):
                send_frame(CODES["n" + digit])
                if wdt: wdt.feed()
                if j + 1 < frames:
                    lab_wait(FRAME_GAP_MS)
            if i + 1 < len(sequence):
                lab_wait(gap_ms)
    finally:
        ir.value(1)
        led_set(1)
    return ("Sent %s (%s): %d frames, %d ms gap, %d ms elapsed. "
            "Player acceptance not confirmed." % (sequence,
            APP_SEQUENCES.get(sequence, "Custom"), 4 * frames, gap_ms,
            time.ticks_diff(time.ticks_ms(), start)))

def send_secret_macro(sequence, gap_ms, lead_repeat, frames):
    if sequence not in SECRET_BY_CODE:
        raise ValueError("Unknown secret sequence")
    if not (0 <= gap_ms <= 1500):
        raise ValueError("Gap must be 0..1500 milliseconds")
    if lead_repeat not in (0, 1, 2):
        raise ValueError("REPEAT lead-in must be 0, 1, or 2")
    if frames not in (1, 2):
        raise ValueError("Frames per key must be 1 or 2")

    # Start with zero REPEAT frames by default.
    key_names = ["repeat"] * lead_repeat
    key_names.extend("n" + digit for digit in sequence)
    total_frames = len(key_names) * frames
    start = time.ticks_ms()
    led_set(0)
    try:
        for i, key in enumerate(key_names):
            for j in range(frames):
                send_frame(CODES[key])
                if wdt: wdt.feed()
                if j != frames - 1:
                    time.sleep_ms(FRAME_GAP_MS)
            if i != len(key_names) - 1 and gap_ms:
                time.sleep_ms(gap_ms)
    finally:
        ir.value(1)
        led_set(1)

    elapsed = time.ticks_diff(time.ticks_ms(), start)
    return ("Sent %s (%s) | REPEAT x%d | %d frame(s)/key | "
            "%d ms between keys | %d frames | elapsed %d ms"
            % (sequence, SECRET_BY_CODE[sequence][1], lead_repeat,
               frames, gap_ms, total_frames, elapsed))

# ---------------------------------------------------------------- web page

HTML = """<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="theme-color" content="#14161b">
<title>BD-JM51 Remote</title>
<style>
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
body{
 background:#14161b;color:#eee;margin:0;
 font-family:-apple-system,Roboto,Arial,sans-serif;
 padding:12px 12px 70px;user-select:none;-webkit-user-select:none;
}
main{max-width:420px;margin:0 auto}
h1{font-size:18px;margin:4px 0 12px;text-align:center;color:#9aa4b2;font-weight:600}
button{
 background:#2b3140;color:#eee;border:0;border-radius:12px;
 min-height:52px;font-size:15px;width:100%;
 touch-action:manipulation;
}
button:active{background:#4a5470;transform:scale(.97)}
.grid{display:grid;gap:8px;margin:8px 0}
.c2{grid-template-columns:repeat(2,1fr)}
.c3{grid-template-columns:repeat(3,1fr)}
.c4{grid-template-columns:repeat(4,1fr)}
.c5{grid-template-columns:repeat(5,1fr)}
.pad button{min-height:62px}
.pad .ok{background:#2563ab}
.sm{min-height:44px;font-size:13px;background:#232834}
.pw{background:#a83232}
.play{background:#17794a}
.red{background:#b3262a}.green{background:#1f8a4c}
.yellow{background:#b8921a}.blue{background:#2563ab}
details{background:#1c2029;border-radius:12px;margin:10px 0;padding:0 10px}
summary{padding:14px 4px;color:#9aa4b2;font-size:14px}
details[open] summary{border-bottom:1px solid #2b3140;margin-bottom:6px}
select,input{
 background:#2b3140;color:#eee;border:1px solid #444c5e;
 border-radius:8px;padding:10px;font-size:16px;width:100%;
}
label{font-size:13px;color:#9aa4b2;display:block;margin:8px 0 4px}
pre{
 white-space:pre-wrap;background:#0f1115;color:#a0e5ae;
 border-radius:8px;padding:10px;font-size:12px;min-height:40px;
 user-select:text;-webkit-user-select:text;
}
#st{
 position:fixed;left:0;right:0;bottom:0;padding:14px 16px;
 padding-bottom:calc(14px + env(safe-area-inset-bottom,0px));
 background:#0f1115;color:#a0e5ae;font-size:13px;text-align:center;
 border-top:1px solid #2b3140;
}
#st.bad{color:#ff8a8a}
</style>
</head>
<body>
<main>
<h1>Samsung BD-JM51</h1>
<section style="background:#1c2029;border-radius:12px;padding:10px;margin-bottom:12px">
<h2 style="font-size:15px;margin:0 0 8px;color:#eee">DOOM controls</h2>
<button class="pw" data-app="6666">SUMMON DOOM &middot; 6666</button>
<div class="grid c2">
<button data-app="6667">Exit DOOM &middot; 6667</button>
<button data-app="6668">Status &middot; 6668</button>
</div>
<details>
<summary>Application shortcuts and sequence timing</summary>
<div class="grid c2">
<button class="sm" data-app="8047">Misc screen</button>
<button class="sm" data-app="8593">Enable AutoScript CLI</button>
<button class="sm" data-app="9911">Diagnostics</button>
<button class="sm" data-app="9912">Native test</button>
<button class="sm" data-app="9913">Start worker</button>
<button class="sm" data-app="9914">Stop worker</button>
<button class="sm" data-app="9915">Worker status</button>
</div>
<label for="appgap">Gap after each digit (ms)</label>
<input id="appgap" type="number" min="300" max="1200" step="50" value="600">
<label for="appframes">Frames per digit</label>
<select id="appframes"><option value="1" selected>1 (recommended)</option><option value="2">2 (test only)</option></select>
<label for="appcustom">Custom four-digit sequence</label>
<div class="grid c2"><input id="appcustom" inputmode="numeric" maxlength="4" placeholder="0000"><button id="app-send">Send sequence</button></div>
<p style="font-size:12px;color:#9aa4b2">Timing saved in this browser. One frame per digit avoids duplicate digits. No automatic retries.</p>
</details>
<pre id="appout">Ready. Start DOOM from Home.</pre>
</section>

<div class="grid c2">
<button class="pw" data-k="power">Power</button>
<button data-k="eject">Eject</button>
</div>

<div class="grid c3">
<button class="sm" data-k="home">Home</button>
<button class="sm" data-k="tools">Tools</button>
<button class="sm" data-k="info">Info</button>
</div>
<div class="grid c3">
<button class="sm" data-holdgap="55">Hold INFO 55ms gap</button>
<button class="sm" data-holdgap="35">Hold INFO 35ms gap</button>
<button class="sm" data-holdgap="15">Hold INFO 15ms gap</button>
</div>
<p style="font-size:12px;color:#9aa4b2">First verify a normal INFO tap while a disc is playing. Each hold sends the INFO candidate for 6.3 seconds, changing only the gap between complete Samsung36 frames. No decoder repeat event or version dialog is guaranteed. Further command and timing experiments are available in the programmable RMC laboratory below.</p>

<div class="grid c3 pad">
<button data-k="back">Back</button>
<button data-k="up">&#9650;</button>
<button data-k="exit">Exit</button>
<button data-k="left">&#9664;</button>
<button class="ok" data-k="ok">OK</button>
<button data-k="right">&#9654;</button>
<div></div>
<button data-k="down">&#9660;</button>
<div></div>
</div>

<div class="grid c5">
<button data-k="prev">&#9198;</button>
<button data-k="rewind">&#9194;</button>
<button class="play" data-k="play">&#9654;</button>
<button data-k="forward">&#9193;</button>
<button data-k="next">&#9197;</button>
</div>
<div class="grid c2">
<button data-k="pause">&#9208; Pause</button>
<button data-k="stop">&#9209; Stop</button>
</div>

<div class="grid c4">
<button class="red" data-k="red">&nbsp;</button>
<button class="green" data-k="green">&nbsp;</button>
<button class="yellow" data-k="yellow">&nbsp;</button>
<button class="blue" data-k="blue">&nbsp;</button>
</div>

<details>
<summary>Number pad</summary>
<div class="grid c3">
<button data-k="n1">1</button><button data-k="n2">2</button><button data-k="n3">3</button>
<button data-k="n4">4</button><button data-k="n5">5</button><button data-k="n6">6</button>
<button data-k="n7">7</button><button data-k="n8">8</button><button data-k="n9">9</button>
<div></div><button data-k="n0">0</button><div></div>
</div>
</details>

<details>
<summary>More keys</summary>
<div class="grid c2">
<button class="sm" data-k="audio">Audio</button>
<button class="sm" data-k="subtitle">Subtitle</button>
<button class="sm" data-k="discmenu">Disc menu</button>
<button class="sm" data-k="popup">Pop-up / Title</button>
<button class="sm" data-k="smarthub">Smart Hub</button>
<button class="sm" data-k="search">Search</button>
<button class="sm" data-k="netflix">Netflix</button>
</div>
</details>

<details>
<summary>DVD Region Unlock Timing Tests</summary>
<p style="font-size:13px;color:#9aa4b2">
Use with no disc, at the Home / No Disc screen. These are unverified
community methods; DVD region only, not Blu-ray region.
Choose the player's CURRENT DVD region, not the region you want.
</p>
<label for="region">Current DVD region</label>
<select id="region">
<option value="1" selected>Region 1 (US) - 29334</option>
<option value="2">Region 2 - 57538</option>
<option value="3">Region 3 - 56732</option>
<option value="4">Region 4 - 76884</option>
<option value="5">Region 5 - 53814</option>
<option value="6">Region 6 - 24462</option>
</select>
<label for="repeats">REPEAT button frames</label>
<select id="repeats">
<option value="1" selected>1 frame</option>
<option value="2">2 frames (simulated longer press)</option>
</select>
<div class="grid c3">
<button class="sm" data-region="fast">Fast / 8ms</button>
<button class="sm" data-region="short">20ms gap</button>
<button class="sm" data-region="normal">55ms gap</button>
</div>
<div class="grid c4">
<button class="sm" data-region="human150">150ms</button>
<button class="sm" data-region="human300">300ms</button>
<button class="sm" data-region="human500">500ms</button>
<button class="sm" data-region="human800">800ms</button>
</div>
<p style="font-size:12px;color:#9aa4b2">Gaps are measured from the end of one full IR frame to the start of the next; frame transmission time is additional.</p>
<div class="grid c2">
<button class="sm" data-k="repeat">REPEAT only</button>
<button class="sm" data-k="n9">Set 9 (after indicator)</button>
</div>
<pre id="regionout">Macro is sent entirely by Pico; browser speed does not affect spacing. Each press sends REPEAT + five digits. Inspect TV before pressing Set 9.</pre>
</details>

<details>
<summary>33 Firmware Secret Sequence Tests</summary>
<p style="font-size:13px;color:#9aa4b2">These sequences are from 1017.1, not the installed 1012.0. Some change persistent settings or enter updater paths. Select one; there is no automatic scan.</p>
<label for="secretcode">Secret sequence and probable function</label>
<select id="secretcode">
<option value="8520">01. 8520 - Software information</option>
<option value="8047">02. 8047 - Miscellaneous application resume</option>
<option value="8593">03. 8593 - Enable automatic CLI [CAUTION]</option>
<option value="88377">04. 88377 - Usage / operating time</option>
<option value="53257">05. 53257 - Usage time display</option>
<option value="48273">06. 48273 - Dealer lock / NAND state [CAUTION]</option>
<option value="537878">07. 537878 - Unknown service action 0x10 [CAUTION]</option>
<option value="235878">08. 235878 - Unknown service action 0x15 [CAUTION]</option>
<option value="698378">09. 698378 - Online-update server [CAUTION]</option>
<option value="44636">10. 44636 - Checksum information</option>
<option value="78713">11. 78713 - Unknown service action 0x44 [CAUTION]</option>
<option value="78816">12. 78816 - Unknown service action 0x45 [CAUTION]</option>
<option value="57538">13. 57538 - DVD region 2 handler [CAUTION]</option>
<option value="56732">14. 56732 - DVD region 3 handler [CAUTION]</option>
<option value="76884">15. 76884 - DVD region 4 handler [CAUTION]</option>
<option value="53814">16. 53814 - DVD region 5 handler [CAUTION]</option>
<option value="24462">17. 24462 - DVD region 6 handler [CAUTION]</option>
<option value="40486">18. 40486 - Display ESN</option>
<option value="40484">19. 40484 - Display Wi-Fi region</option>
<option value="712623">20. 712623 - Watchdog status</option>
<option value="8135">21. 8135 - Country information</option>
<option value="8136">22. 8136 - App country / GeoIP</option>
<option value="8137">23. 8137 - Bluetooth debug flag [CAUTION]</option>
<option value="71572">24. 71572 - Firmware-updater path [CAUTION]</option>
<option value="8571">25. 8571 - Enable remote recording [CAUTION]</option>
<option value="8572">26. 8572 - Disable remote recording [CAUTION]</option>
<option value="8573">27. 8573 - Automatic remote-key test [CAUTION]</option>
<option value="8803">28. 8803 - Factory-mode auto-script [CAUTION]</option>
<option value="58910001">29. 58910001 - Set parameter to 70 [CAUTION]</option>
<option value="58910002">30. 58910002 - Set parameter to 85 [CAUTION]</option>
<option value="58910003">31. 58910003 - Set parameter to 90 [CAUTION]</option>
<option value="58910004">32. 58910004 - Set parameter to 100 [CAUTION]</option>
<option value="4410">33. 4410 - KPI server configuration [CAUTION]</option>
</select>
<label for="secretgap">Gap between keys (ms, after each frame)</label>
<input id="secretgap" type="number" min="0" max="1500" step="1" value="150">
<div class="grid c3">
<button class="sm" data-secretgap="20">20 ms</button>
<button class="sm" data-secretgap="55">55 ms</button>
<button class="sm" data-secretgap="150">150 ms</button>
<button class="sm" data-secretgap="300">300 ms</button>
<button class="sm" data-secretgap="500">500 ms</button>
<button class="sm" data-secretgap="800">800 ms</button>
</div>
<label for="secretframes">Frames per key</label>
<select id="secretframes"><option value="1" selected>1 frame (recommended)</option><option value="2">2 frames</option></select>
<label for="secretrepeat">Leading REPEAT frames</label>
<select id="secretrepeat"><option value="0" selected>0 - digits only</option><option value="1">1 REPEAT frame</option><option value="2">2 REPEAT frames</option></select>
<button id="secret-send">Send selected secret sequence</button>
<pre id="secretout">Nothing transmitted yet. Each complete sequence is timed by the Pico.</pre>
</details>


<details>
<summary>Programmable RMC laboratory (no further Pico software updates)</summary>
<p style="font-size:12px;color:#9aa4b2">Internal event codes (such as 0xAF00F) are NOT directly transmissible IR commands. Choose a Samsung36 command/address. All input and timing are set in this browser.</p>
<label>Arbitrary Samsung36 key (1-3 hex digits)</label>
<input id="lab-code" value="71E" maxlength="3">
<label>Samsung36 device address (4 hex digits; standard 2000)</label>
<input id="lab-device" value="2000" maxlength="4">
<label>Repeated full-frame hold duration (milliseconds)</label>
<input id="lab-duration" type="number" min="100" max="15000" value="6300">
<label>Gap after each complete frame (milliseconds)</label>
<input id="lab-gap" type="number" min="0" max="250" value="15">
<button id="lab-hold" class="sm">Send configured hold</button>
<p style="font-size:12px;color:#9aa4b2">The full frame itself takes roughly 62.5ms. A gap of 15ms means a frame period of about 77.5ms, not 15ms.</p>
<label>One-step-at-a-time 12-bit command exploration</label>
<input id="lab-scan" value="728" maxlength="3">
<button id="lab-next" class="sm">Send this code once and advance to the next</button>
<label>Programmable multi-step command macro</label>
<input id="lab-plan" value="seq8593,w1500,khome" maxlength="450">
<p style="font-size:12px;color:#9aa4b2">Comma-separated instructions: <code>seq8593</code> secret digits, <code>w1000</code> wait, <code>khome</code> named key, <code>x71e</code> raw key, <code>hinfo-6300-15</code> hold INFO for 6.3s with 15ms gaps. Max 35 steps.</p>
<div class="grid c2">
<button class="sm" data-plan="seq8593,w1500">Enable CLI 8593</button>
<button class="sm" data-plan="seq8593,w1500,seq8573">CLI then Auto remote test</button>
</div>
<button id="lab-run" class="sm">Execute macro on Pico</button>
<pre id="labout">No lab test sent.</pre>
</details>

<details>
<summary>Settings and diagnostics</summary>
<label for="rep">Frames per button press</label>
<select id="rep">
<option value="1">1</option>
<option value="2" selected>2</option>
<option value="3">3</option>
</select>

<label for="code">Custom code (3 hex digits: 7 + command byte)</label>
<div class="grid c2">
<input id="code" value="700" maxlength="3">
<button id="send">Transmit</button>
</div>

<label>Electrical checks</label>
<div class="grid c3">
<button class="sm" data-d="/gpio">Read RMC</button>
<button class="sm" data-d="/pulse">Pulse test</button>
<button class="sm" data-d="/irtest">IR activity</button>
</div>

<pre id="out">Ready.</pre>
</details>
</main>

<div id="st">Ready</div>

<script>
var busy = false;
var st = document.getElementById('st');
var out = document.getElementById('out');
var rep = document.getElementById('rep');

try {
  var saved = localStorage.getItem('rep');
  if (saved) { rep.value = saved; }
} catch (e) {}

rep.addEventListener('change', function () {
  try { localStorage.setItem('rep', rep.value); } catch (e) {}
});

function show(text, bad) {
  st.textContent = text;
  st.className = bad ? 'bad' : '';
}

async function call(url, full) {
  if (busy) { return; }
  busy = true;
  show('Working...');
  if (full) { out.textContent = 'Running...'; }
  try {
    var r = await fetch(url, {cache: 'no-store'});
    var t = await r.text();
    if (full) { out.textContent = t; }
    show(r.ok ? (full ? 'Done' : t) : 'Error ' + r.status + ': ' + t, !r.ok);
  } catch (e) {
    show('Network error: ' + e, true);
    if (full) { out.textContent = 'Network error: ' + e; }
  }
  busy = false;
}

async function labCall(url) {
  if (busy) return;
  busy = true;
  show('Running RMC lab test...');
  var display=document.getElementById('labout');
  display.textContent='Running...';
  try {
    var r=await fetch(url,{cache:'no-store'});
    var t=await r.text();
    display.textContent=t;
    show(r.ok?'Lab test complete':'Error '+r.status+': '+t,!r.ok);
  } catch(e) {
    display.textContent='Network error: '+e;
    show('Network error: '+e,true);
  }
  busy=false;
}

async function secretCall(url) {
  if (busy) { return; }
  busy = true;
  show('Sending selected sequence...');
  var display = document.getElementById('secretout');
  try {
    var r = await fetch(url, {cache:'no-store'});
    var t = await r.text();
    display.textContent = t;
    show(r.ok ? 'Sequence complete' : 'Error ' + r.status + ': ' + t, !r.ok);
  } catch (e) {
    display.textContent = 'Network error: ' + e;
    show('Network error: ' + e, true);
  }
  busy = false;
}

var appgap = document.getElementById('appgap');
var appframes = document.getElementById('appframes');
try {
  var ag = localStorage.getItem('appgap');
  var af = localStorage.getItem('appframes');
  if (ag && Number(ag)>=300 && Number(ag)<=1200) appgap.value=ag;
  if (af==='1' || af==='2') appframes.value=af;
} catch(e) {}
[appgap, appframes].forEach(function(el) {
  el.addEventListener('change', function() {
    try { localStorage.setItem(el.id,el.value); } catch(e) {}
  });
});
async function appCall(seq, custom) {
  if (busy) return;
  var gap=Number(appgap.value), frames=appframes.value;
  if (!/^[0-9]{4}$/.test(seq) || !Number.isInteger(gap) || gap<300 || gap>1200) {
    show('Four digits and a 300-1200 ms gap required',true); return;
  }
  if ((custom || seq==='8593') && !window.confirm('Send sequence '+seq+'? It may change player state.')) return;
  busy=true;
  var display=document.getElementById('appout');
  display.textContent='Transmitting '+seq+'...';
  show('Sending '+seq+'...');
  try {
    var r=await fetch('/app?seq='+seq+'&gap='+gap+'&frames='+frames+'&ack=YES',{cache:'no-store'});
    var t=await r.text();
    display.textContent=t;
    show(r.ok?'Sequence transmitted (not verified by player)':'Error '+r.status+': '+t,!r.ok);
  } catch(e) {
    display.textContent='Network error: '+e+'; check player before retrying.';
    show('Network error; check player before retrying',true);
  } finally { busy=false; }
}

document.addEventListener('click', function (e) {
  var b = e.target.closest('button');
  if (!b) { return; }
  if (busy) return;
  if (b.dataset.app) {
    appCall(b.dataset.app,false); return;
  } else if (b.id === 'app-send') {
    appCall(document.getElementById('appcustom').value.trim(),true); return;
  } else if (b.id === 'lab-hold') {
    var key = document.getElementById('lab-code').value.trim();
    var addr = document.getElementById('lab-device').value.trim();
    var duration = document.getElementById('lab-duration').value;
    var gap = document.getElementById('lab-gap').value;
    if (!/^[0-9a-f]{1,3}$/i.test(key) || !/^[0-9a-f]{1,4}$/i.test(addr)) {
      show('Use a 1-3 hex key and 1-4 hex device address', true); return;
    }
    labCall('/labhold?code='+key+'&device='+addr+'&duration='+duration+'&gap='+gap);
    return;
  } else if (b.id === 'lab-next') {
    var elem=document.getElementById('lab-scan');
    var key=elem.value.trim();
    if (!/^[0-9a-f]{1,3}$/i.test(key)) {show('Hex key required',true);return;}
    var val=parseInt(key,16);
    var next=val<4095?val+1:0;
    elem.value=('000'+next.toString(16).toUpperCase()).slice(-3);
    try{localStorage.setItem('lab-scan',elem.value);}catch(e){}
    call('/send?code='+key+'&repeat=1',false);
    return;
  } else if (b.dataset.plan) {
    document.getElementById('lab-plan').value=b.dataset.plan;
  } else if (b.id === 'lab-run') {
    var plan=document.getElementById('lab-plan').value.trim().toLowerCase().replace(/\\s+/g,'');
    if (!/^[a-z0-9_,-]+$/.test(plan) || plan.length>450) {
      show('Plan contains unsupported characters',true);return;
    }
    labCall('/lab?plan='+plan);
    return;
  } else if (b.dataset.secretgap) {
    document.getElementById('secretgap').value = b.dataset.secretgap;
  } else if (b.id === 'secret-send') {
    var sel = document.getElementById('secretcode');
    var seq = sel.value;
    var caution = sel.options[sel.selectedIndex].text.indexOf('[CAUTION]') !== -1;
    var gap = document.getElementById('secretgap').value;
    var frames = document.getElementById('secretframes').value;
    var repeat = document.getElementById('secretrepeat').value;
    var gapInt = Number(gap);
    if (!Number.isInteger(gapInt) || gapInt < 0 || gapInt > 1500) {
      show('Gap must be an integer from 0 to 1500ms', true);
      return;
    }
    if (caution && !window.confirm(
        'CAUTION: ' + seq + ' may change persistent settings or start a factory/update action. Send it anyway?')) {
      return;
    }
    var ack = caution ? '&ack=YES' : '';
    var url = '/secret?seq=' + seq + '&gap=' + gapInt +
              '&frames=' + frames + '&lead=' + repeat + ack;
    document.getElementById('secretout').textContent = 'Sending ' + seq + '...';
    secretCall(url);
  } else if (b.dataset.holdgap) {
    var gapMs = b.dataset.holdgap;
    if (!window.confirm('Repeat only INFO (0x71E) for 6.3 seconds using '+gapMs+'ms gaps? This may not count as a true long press.')) { return; }
    call('/holdinfo?ack=YES&gap='+gapMs, false);
  } else if (b.dataset.region) {
    var r = document.getElementById('region').value;
    var n = document.getElementById('repeats').value;
    call('/region?region=' + r + '&speed=' + b.dataset.region + '&repeats=' + n, false);
  } else if (b.dataset.k) {
    if (navigator.vibrate) { navigator.vibrate(15); }
    call('/send?cmd=' + b.dataset.k + '&repeat=' + (b.dataset.k === 'n9' ? '1' : rep.value), false);
  } else if (b.dataset.d) {
    call(b.dataset.d, true);
  } else if (b.id === 'send') {
    var code = document.getElementById('code').value.trim();
    if (!/^[0-9a-fA-F]{1,3}$/.test(code)) {
      show('Invalid hex code', true);
      return;
    }
    call('/send?code=' + code + '&repeat=' + rep.value, false);
  }
});
</script>
</body>
</html>
"""


# ---------------------------------------------------------------- helpers

def parse_request(path):
    if "?" not in path:
        return path, {}

    route, query = path.split("?", 1)
    params = {}

    for item in query.split("&"):
        if "=" in item:
            key, value = item.split("=", 1)
            params[key] = value

    return route, params


def response(conn, text, status="200 OK", content_type="text/plain"):
    data = text.encode("utf-8")
    header = (
        "HTTP/1.1 " + status + "\r\n"
        "Content-Type: " + content_type + "; charset=utf-8\r\n"
        "Content-Length: " + str(len(data)) + "\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n\r\n"
    )

    conn.sendall(header.encode())
    conn.sendall(data)


# ---------------------------------------------------------------- diagnostics

def pulse_test():
    # Only briefly pull RMC low. No sustained LOW diagnostic mode.
    ir.value(1)
    time.sleep_ms(5)
    before = ir.value()

    try:
        ir.value(0)
        time.sleep_us(200)
        during = ir.value()
        time.sleep_us(1800)
    finally:
        ir.value(1)

    time.sleep_ms(5)
    after = ir.value()

    result = (
        "Released before: %d\n"
        "Pulled LOW:      %d\n"
        "Released after:  %d\n"
        % (before, during, after)
    )

    if before == 1 and during == 0 and after == 1:
        result += "\nGPIO switching test: PASS"
    else:
        result += "\nGPIO switching test: CHECK"

    result += (
        "\n\nThis checks the Pico GPIO pad."
        "\nIt does not confirm the signal"
        "\nreaches the Blu-ray processor."
    )

    return result


def detect_ir_activity():
    """Count IR receiver output transitions on GP27 for two seconds.

    GP27 is INPUT during measurement so the Pico cannot drive RMC.
    Requires the Blu-ray RMC line to provide its own 3.3 V pull-up.
    """
    ir.value(1)  # Release open-drain output first.
    ir.init(Pin.IN)  # No internal pull.

    transitions = 0
    low_samples = 0
    high_samples = 0
    initial_level = ir.value()

    try:
        previous = initial_level
        start = time.ticks_ms()
        while time.ticks_diff(time.ticks_ms(), start) < 2000:
            current = ir.value()
            if current != previous:
                transitions += 1
                previous = current
            if current:
                high_samples += 1
            else:
                low_samples += 1
            time.sleep_us(100)
    finally:
        # Restore the open-drain output, released HIGH.
        ir.init(Pin.OPEN_DRAIN, value=1)

    result = (
        "IR ACTIVITY TEST\n"
        "Duration: 2 seconds\n"
        "Initial level: %s\n"
        "Transitions: %d\n"
        "LOW samples: %d\n"
        "HIGH samples: %d\n\n"
        % ("HIGH" if initial_level else "LOW",
           transitions, low_samples, high_samples)
    )
    if transitions > 5:
        result += "IR activity detected (compare with no-button baseline)."
    elif transitions:
        result += "A few signal changes detected."
    else:
        result += "No signal changes detected."
    result += "\nGPIO activity alone does not prove continuity to the player CPU."
    return result


# Last captured waveform is stored in RAM and cleared on reboot.
last_wave = None


def capture_waveform():
    """Capture one demodulated IR frame (LOW/HIGH durations, microseconds).

    Waits up to 3 seconds for the start. Polling-based and approximate.
    During capture GP27 is an input.
    """
    global last_wave
    last_wave = None
    ir.value(1)
    ir.init(Pin.IN)  # No internal pull; RMC provides idle HIGH.

    try:
        if ir.value() == 0:
            return "RMC is LOW before capture; release the line and retry."
        deadline = time.ticks_ms()
        while ir.value() == 1:
            if time.ticks_diff(time.ticks_ms(), deadline) >= 3000:
                return "No IR signal within 3 seconds. Try again and press the remote immediately."
            time.sleep_us(50)

        durations = []
        current_level = 0
        phase_start = time.ticks_us()
        capture_start = phase_start
        state = machine.disable_irq()
        try:
            while len(durations) < 200:
                now = time.ticks_us()
                elapsed = time.ticks_diff(now, capture_start)
                phase_elapsed = time.ticks_diff(now, phase_start)
                if elapsed >= 150000:
                    break
                level = ir.value()
                if level != current_level:
                    if phase_elapsed <= 0:
                        phase_elapsed = 1
                    durations.append(phase_elapsed)
                    current_level = level
                    phase_start = now
                elif current_level == 1 and phase_elapsed >= 14000:
                    break  # inter-frame gap: first frame ended
        finally:
            machine.enable_irq(state)

        if current_level != 1 or len(durations) < 12:
            return ("Incomplete/noisy capture (%d edges); try a single short remote press."
                    % len(durations))
        if len(durations) > 199:
            return "Capture too long; press and release the remote briefly."
        if any(x < 60 or x > 16000 for x in durations):
            return "Unusual pulse durations; try again with a clearer IR signal."
        last_wave = durations
        return ("IR WAVEFORM CAPTURED\n"
                "Edges: %d\n"
                "Recorded duration: %d us\n"
                "Starts LOW; durations alternate LOW/HIGH.\n\n"
                "Durations (microseconds):\n%s\n\n"
                "Saved in Pico RAM; Replay is enabled."
                % (len(durations), sum(durations),
                   ", ".join(str(x) for x in durations)))
    finally:
        ir.init(Pin.OPEN_DRAIN, value=1)


def replay_waveform():
    """Replay the latest captured frame once, with bounded duration."""
    wave = last_wave
    if not wave:
        return "Nothing captured. Capture a frame first."
    if len(wave) < 12 or len(wave) > 200 or sum(wave) > 150000:
        return "Capture rejected by replay safety limits."

    # Only open-drain LOW, otherwise release (never drives HIGH).
    state = machine.disable_irq() if LOCK_IRQ else None
    try:
        for i, width in enumerate(wave):
            ir.value(0 if i % 2 == 0 else 1)
            time.sleep_us(width)
    finally:
        ir.value(1)
        if state is not None:
            machine.enable_irq(state)
    return ("Replayed %d phases (%d us).\n"
            "The Pico cannot tell whether the player accepted the signal."
            % (len(wave), sum(wave)))


# ---------------------------------------------------------------- routing

def handle(path):
    route, p = parse_request(path)

    if route == "/":
        return HTML, "text/html"

    if route == "/favicon.ico":
        return "", "image/x-icon"

    if route == "/app":
        seq = p.get("seq", "")
        if (seq not in APP_SEQUENCES or seq == "8593") and p.get("ack") != "YES":
            raise ValueError("Explicit acknowledgement required")
        return send_app_macro(seq, int(p.get("gap", "600")),
                              int(p.get("frames", "1"))), "text/plain"

    if route == "/region":
        region = p.get("region", "1")
        speed = p.get("speed", "short")
        repeats_raw = p.get("repeats", "1")
        if repeats_raw not in ("1", "2"):
            raise ValueError("Invalid REPEAT count")
        return send_region_macro(region, speed, int(repeats_raw)), "text/plain"

    if route == "/secret":
        sequence = p.get("seq", "")
        entry = SECRET_BY_CODE.get(sequence)
        if entry is None:
            raise ValueError("Invalid secret sequence")
        if entry[2] and p.get("ack") != "YES":
            raise ValueError("Explicit CAUTION acknowledgement required")
        gap_raw = p.get("gap", "150")
        lead_raw = p.get("lead", "0")
        frames_raw = p.get("frames", "1")
        if not gap_raw.isdigit() or not lead_raw.isdigit() or not frames_raw.isdigit():
            raise ValueError("Non-numeric timing parameter")
        gap = int(gap_raw)
        lead = int(lead_raw)
        frames = int(frames_raw)
        return send_secret_macro(sequence, gap, lead, frames), "text/plain"

    if route == "/holdinfo":
        if p.get("ack") != "YES":
            raise ValueError("Explicit confirmation required")
        gap_raw = p.get("gap", "55")
        if gap_raw not in ("55", "35", "15"):
            raise ValueError("Unsupported full-frame gap")
        return test_display_hold(int(gap_raw)), "text/plain"

    if route == "/labhold":
        key=p.get('code','71E')
        device=p.get('device','2000')
        if not (1<=len(key)<=3 and 1<=len(device)<=4):
            raise ValueError('Invalid code/address length')
        return lab_hold(int(key,16),int(p.get('duration','6300')),
                        int(p.get('gap','15')),int(device,16)), 'text/plain'

    if route == "/lab":
        return lab_run(p.get('plan','')), 'text/plain'

    if route == "/send":
        count = int(p.get("repeat", "2"))
        if count not in (1, 2, 3):
            raise ValueError("Invalid repeat count")

        if "cmd" in p:
            name = p["cmd"]
            if name not in CODES:
                raise ValueError("Unknown command")
            code = CODES[name]
        elif "code" in p:
            raw = p["code"]
            if not 1 <= len(raw) <= 3:
                raise ValueError("Invalid code length")
            code = int(raw, 16)
            name = "custom"
        else:
            raise ValueError("Missing command")

        led_set(0)
        try:
            for i in range(count):
                send_frame(code)
                if i < count - 1:
                    time.sleep_ms(FRAME_GAP_MS)
        finally:
            led_set(1)

        level = gpio_status()
        return ("Sent %s (0x%03X) x%d - RMC %s"
                % (name, code, count, "HIGH" if level else "LOW")), "text/plain"

    if route == "/gpio":
        level = gpio_status()
        return (
            "GP27 / RMC input: %s (%d)\n"
            "Pico is releasing the line.\n"
            "HIGH is the expected idle state."
            % ("HIGH" if level else "LOW", level)
        ), "text/plain"

    if route == "/pulse":
        return pulse_test(), "text/plain"

    if route == "/irtest":
        return detect_ir_activity(), "text/plain"

    if route == "/capture":
        return capture_waveform(), "text/plain"

    if route == "/replay":
        return replay_waveform(), "text/plain"

    raise ValueError("Unknown endpoint")


# ---------------------------------------------------------------- Wi-Fi

wlan = network.WLAN(network.STA_IF)

try:
    network.hostname(HOSTNAME)
except Exception as e:
    print("Hostname not set:", e)

wlan.active(True)

try:
    wlan.config(pm=0xa11140)  # disable Wi-Fi power saving for snappier response
except Exception as e:
    print("Power-save setting not applied:", e)

if STATIC_IP:
    wlan.ifconfig(STATIC_IP)

print("Connecting to Wi-Fi...")
wlan.connect(SSID, PASSWORD)

for i in range(30):
    if wlan.isconnected():
        break
    time.sleep(1)

if not wlan.isconnected():
    raise RuntimeError("Wi-Fi connection failed")

led_set(1)
ip = wlan.ifconfig()[0]
print("BD-JM51 remote ready:")
print("http://" + ip)

# ---------------------------------------------------------------- server

s = socket.socket()
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.bind(("0.0.0.0", 80))
s.listen(3)
s.settimeout(1)  # so the loop wakes up regularly

# 3 = watchdog reset, 1 = power-on. Visible in Thonny after a crash.
print("Reset cause:", machine.reset_cause())

wdt = machine.WDT(timeout=8000) if USE_WATCHDOG else None

while True:
    if wdt:
        wdt.feed()

    if not wlan.isconnected():
        print("Wi-Fi lost, reconnecting")
        led_set(0)
        wlan.connect(SSID, PASSWORD)
        time.sleep(2)
        if wlan.isconnected():
            led_set(1)
        continue

    conn = None

    try:
        conn, addr = s.accept()
    except OSError:
        continue  # accept timed out

    try:
        conn.settimeout(5)

        data = conn.recv(1024)
        line = data.decode("utf-8", "ignore").split("\r\n")[0]
        fields = line.split(" ")

        if len(fields) < 2 or fields[0] != "GET":
            response(conn, "Bad request", "400 Bad Request")
            continue

        try:
            body, kind = handle(fields[1])
            response(conn, body, content_type=kind)
        except (ValueError, KeyError) as e:
            response(conn, "Request error: " + str(e), "400 Bad Request")
        except Exception as e:
            print("Handler error:", repr(e))
            response(conn, "Error: " + repr(e), "500 Internal Server Error")

    except Exception as e:
        print("HTTP error:", e)

    finally:
        if conn:
            try:
                conn.close()
            except Exception:
                pass

