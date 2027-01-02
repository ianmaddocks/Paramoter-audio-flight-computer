# ParaVario v1.22.0

Release tag `v1.22.0`, built as the `release` PlatformIO environment.
Changes since `v1.21.27`.

## Before you update: the web page is now installed separately
The phone page is a file on the vario, no longer part of the firmware. **Do not update with *Check for updates* unless
you have a computer to hand**: that installs only the firmware, and the vario then shows "web page is not installed".
From the project folder, joined to the vario's Wi-Fi:

```bash
pio run -e release -t upload
python tools/upload_web.py
```

Neither erases flight logs. If the vario runs short of space it removes the page before any flight log; run the second
command again.

## Telemetry to a second board (ESP-NOW)
- The vario broadcasts position, heights, climb rate, speed, track and battery 5 times a second to a second XIAO ESP32-C3.
- The receiver (`espnow_receiver/`) shows them on its own web page and counts lost frames. See the README.
- Broadcast only: no encryption or acknowledgements, not for anything safety-critical.
