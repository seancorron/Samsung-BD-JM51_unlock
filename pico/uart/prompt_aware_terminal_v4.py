from machine import UART, Pin
import time
import gc

BAUD = 921600
TIMEOUT = 30000

uart = UART(
    0,
    baudrate=BAUD,
    tx=Pin(0),
    rx=Pin(1),
    bits=8,
    parity=None,
    stop=1,
    rxbuf=16384
)

UBOOT_PROMPT = b"mt8553_base #"
LINUX_PROMPTS = (
    b"/ #",
    b"-sh-3.2#",
    b"~ #",
    b"/tmp #"
)

mode = "UNKNOWN"


def detect_prompt(data):
    data = data.rstrip()

    if data.endswith(b"Password:"):
        return "SAMSUNG-AUTH"

    last_line = data.split(b"\n")[-1].strip()

    if last_line.startswith(b"Command") and last_line.endswith(b">"):
        return "SAMSUNG-CLI"

    if data.endswith(b"CLI is OFF"):
        return "SAMSUNG-OFF"

    if data.endswith(UBOOT_PROMPT):
        return "U-BOOT"

    for prompt in LINUX_PROMPTS:
        if data.endswith(prompt):
            return "LINUX"

    return None


def send(data):
    if isinstance(data, str):
        data = data.encode()

    uart.write(data)


def receive(timeout=30000, wait_prompt=True):
    global mode

    tail = b""
    total = 0
    start = time.ticks_ms()
    last_rx = start

    while time.ticks_diff(
        time.ticks_ms(), start
    ) < timeout:

        if uart.any():
            data = uart.read(512)

            if data:
                total += len(data)
                last_rx = time.ticks_ms()

                print(
                    data.decode("ascii", "replace"),
                    end=""
                )

                tail = (tail + data)[-512:]

        else:
            idle = time.ticks_diff(
                time.ticks_ms(), last_rx
            )

            detected = detect_prompt(tail)

            if detected:
                mode = detected

                if wait_prompt and idle >= 200:
                    print()
                    gc.collect()
                    return True

            if total > 0 and idle >= 1500:
                break

            time.sleep_ms(1)

    detected = detect_prompt(tail)

    if detected:
        mode = detected

    print()
    print(
        "[Receive finished:",
        total,
        "bytes | Mode:",
        mode + "]"
    )

    gc.collect()
    return bool(detected)


def command(cmd):
    send(cmd + "\r")
    receive(TIMEOUT)


def monitor():
    global mode

    print("[Monitoring UART]")
    print("[Ctrl+C returns to terminal]")

    tail = b""

    try:
        while True:
            if uart.any():
                data = uart.read(512)

                if data:
                    print(
                        data.decode(
                            "ascii", "replace"
                        ),
                        end=""
                    )

                    tail = (tail + data)[-512:]

                    detected = detect_prompt(tail)

                    if detected:
                        mode = detected
            else:
                time.sleep_ms(1)

    except KeyboardInterrupt:
        print("\n[Monitor stopped]")


def autoboot():
    global mode

    print("[Armed for U-Boot interception]")
    print("[Cold boot the player now]")
    print("[Ctrl+C cancels interception]")

    tail = b""
    active = False
    sent = 0
    last_send = time.ticks_ms()

    try:
        while True:

            if uart.any():
                data = uart.read(512)

                if data:
                    print(
                        data.decode(
                            "ascii", "replace"
                        ),
                        end=""
                    )

                    tail = (tail + data)[-512:]

                    if b"U-Boot-2009.08" in tail:
                        active = True

                    if UBOOT_PROMPT in tail:
                        mode = "U-BOOT"

                        print(
                            "\n[U-Boot intercepted]"
                        )
                        print("CRs sent:", sent)

                        time.sleep_ms(300)

                        # Stop CR transmission and
                        # drain remaining responses.
                        receive(1500)

                        return

                    if b"Starting_kernel" in tail:
                        print(
                            "\n[Kernel already starting]"
                        )
                        mode = "UNKNOWN"
                        return

            if active:
                now = time.ticks_ms()

                if time.ticks_diff(
                    now, last_send
                ) >= 5:
                    send(b"\r")
                    sent += 1
                    last_send = now

            time.sleep_ms(1)

    except KeyboardInterrupt:
        print("\n[Interception cancelled]")


def help_menu():
    print("""
LOCAL TERMINAL COMMANDS
-------------------------------
!help        Show this menu
!monitor     Continuous UART monitoring (use Ctrl+C to exit)
!boot        Intercept U-Boot on cold boot
!enter       Send Enter
!ctrlc       Send Ctrl+C to player
!clear       Send Ctrl+U to player
!escape      Send Escape
!status      Show terminal status
!timeout N   Set timeout in seconds
!quit        Exit terminal

All other input is sent directly
to the player's UART.
-------------------------------
""")


print("================================")
print("BD-JM51 Universal Terminal V4")
print("921600 baud | GP0 TX | GP1 RX")
print("U-Boot / Linux / Samsung CLI")
print("================================")

help_menu()

# Listen briefly without sending anything.
receive(500)

while True:
    try:
        cmd = input(mode + "> ")

        if cmd == "!help":
            help_menu()

        elif cmd == "!monitor":
            monitor()

        elif cmd == "!boot":
            autoboot()

        elif cmd == "!enter":
            send(b"\r")
            receive(3000)

        elif cmd == "!ctrlc":
            send(b"\x03")
            receive(3000)

        elif cmd == "!clear":
            send(b"\x15")
            receive(1000)

        elif cmd == "!escape":
            send(b"\x1b")
            receive(1000)

        elif cmd == "!status":
            print("Mode:", mode)
            print("Baud:", BAUD)
            print("Timeout:", TIMEOUT, "ms")

        elif cmd.startswith("!timeout "):
            try:
                seconds = int(cmd.split()[1])
                if seconds > 0:
                    TIMEOUT = seconds * 1000
                    print("Timeout:", seconds, "seconds")
            except ValueError:
                print("Invalid timeout")

        elif cmd == "!quit":
            print("Terminal stopped.")
            break

        else:
            command(cmd)

    except KeyboardInterrupt:
        print("\n[Returned to local terminal]")

    except Exception as e:
        print("\n[Error]", e)