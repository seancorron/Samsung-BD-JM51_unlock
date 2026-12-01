# Native Home remote sequences
Core commands (original Samsung remote or compatible remote): 8593 Auto CLI; 9921 Blu-ray A; 9922 B; 9923 C; 9925 region status; 

Optional DOOM only: 6666 DOOM launch; 6667 stop; 6668 status; 

Optional diagnostics only: 9911 diagnostics; 9912 native test; 9913 start worker; 9914 stop worker; 9915 worker status. Internal 9920 notification trigger is not an ordinary user shortcut. 8047 is native display preparation. RMC dispatcher accepts MTK_IR repeat00, four digits within three-second gaps. DOOM exits via F12 keyboard or Start+Select controller; wired Switch-compatible 057e:2009 tested. Standalone DOOM Home transitions/notifications retained.

DOOM recognizes Dell KB216 USB keyboard VID:PID `413c:2113` and the named BDJM51 virtual gamepad, not arbitrary keyboard/gamepad IDs. The native HID module is loaded by startup; generic keyboard support beyond the tested hardware is not established. Pico W source variants are historical working development tools, with Wi-Fi placeholders; use your own local wifi_secrets.py and do not commit it. RMC GP27, common ground, 3.3V signal limit; check electrical compatibility before wiring. Do not run unrelated factory macros.
