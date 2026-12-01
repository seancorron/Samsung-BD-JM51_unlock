from machine import UART, Pin
import time
import gc

uart = UART(
    0,
    baudrate=921600,
    tx=Pin(0),
    rx=Pin(1),
    bits=8,
    parity=None,
    stop=1,
    rxbuf=16384
)

START = b"U-Boot-2009.08"
PROMPT = b"mt8553_base #"
STOP = b"Starting_kernel"

buf = bytearray(256)
capture = bytearray(16384)

pos = 0
tail = b""
sending = False
started = False
prompt_found = False
kernel_found = False
sent = 0

gc.collect()

print("Ready. Cold boot the player.")
print("Press Ctrl+C to finish.")

try:
    while True:
        if uart.any():
            n = uart.readinto(buf)

            if n:
                chunk = bytes(memoryview(buf)[:n])
                tail = (tail + chunk)[-256:]

                remaining = len(capture) - pos
                if remaining > 0:
                    count = min(n, remaining)
                    capture[pos:pos+count] = chunk[:count]
                    pos += count

                if not started and START in tail:
                    started = True
                    sending = True

                if PROMPT in tail:
                    prompt_found = True
                    sending = False
                    break

                if STOP in tail:
                    kernel_found = True
                    sending = False
                    break

        if sending:
            uart.write(b"\r")
            sent += 1

        time.sleep_us(200)

except KeyboardInterrupt:
    pass

print("\n===== RESULTS =====")
print("U-Boot detected:", started)
print("ENTER characters queued:", sent)
print("U-Boot prompt:", prompt_found)
print("Kernel startup:", kernel_found)

print("\n===== CAPTURE =====")

for i in range(0, pos, 512):
    print(
        capture[i:min(i+512, pos)].decode(
            "ascii", "replace"
        ),
        end=""
    )
