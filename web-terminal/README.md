# WEXP Web Serial Terminal

Source fork of [geo-tp’s Web Serial Terminal](https://geo-tp.github.io/ESP32-Bit-Pirate/web-tools/web-serial-terminal/) at [54c63650a101ab0936153bcb44f85b0aae21ae1b](https://github.com/geo-tp/ESP32-Bit-Pirate/tree/54c63650a101ab0936153bcb44f85b0aae21ae1b/web-tools/web-serial-terminal). Includes the original serial transport, xterm.js 5.5.0, FitAddon 0.10.0, theme controls and terminal component. The WEXP integration adapts the landing text, local paths, log name and settings namespace, and adds a manual Mode 26 button. License notices included.

From this directory run `python3 -m http.server 8765 --bind 127.0.0.1` and open http://localhost:8765 in Chrome or Edge. On Mac, `bash Start.command` starts the server and opens the browser. Stop the server with Control-C. No network downloads are needed to run the terminal.

Attach the **S3** to the computer running the browser. Close other port owners. Connect at 115200 8N1. At an empty HIZ prompt use WEXP once, then check the device prompt. The button only sends `mode wexp` with the configured Enter sequence. It never sends on connect or chooses a host. Firmware must implement Mode 26. On PHOSPHOR USB CLI builds, use HELP or C5 INFO to check supported commands. For a line-based firmware without echo, enable local echo before connecting. Disable echo for sensitive input. Logs can contain private device output.

A browser serial session is separate from an Armbian SSH session. No TCP proxy, firmware update or Wi-Fi credential capture is included.
