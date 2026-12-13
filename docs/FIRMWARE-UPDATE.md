# C5 Firmware Update Center

<img src="../assets/firmware-paths.svg" alt="USB recovery and proposed OTA maintenance paths" width="100%">

[Repository home](../README.md) · [Download interactive HTML dashboard](https://raw.githubusercontent.com/24gb86mgyr-cmd/BitPirateC5WirelessExpander/main/docs/firmware-center.html) · [Release index](https://github.com/24gb86mgyr-cmd/BitPirateC5WirelessExpander/releases)

Save the dashboard HTML locally and open it in a browser. It contains an interactive manual preflight checklist, not a device connection or upload service.

**Status: USB recovery tooling available; wireless OTA not implemented or validated for the deployed v6.7 bridge.** No project release binary is currently published. This page does not flash anything.

## USB browser flasher (initial install or recovery)

[Open Espressif's Web Serial flasher](https://espressif.github.io/esptool-js/) in Chrome or Edge. This is a USB tool, not a wireless updater. For the reference DOIT/HW-983 ESP32-C5 N8R8 board, the previously validated upload route is the USB-to-UART connector. Native USB enumeration alone does not establish flash compatibility.

Use only a verified project-specific build for the exact chip, flash size, partition layout and memory settings. Obtain image offsets from that build's flash arguments; never guess them. Preserve the working sketch, settings and a secure local recovery backup first. Do not erase flash, replace the partition table or use the experimental v6.9 candidate as a production upgrade. See [build notes](BUILD.md) and [C5 esptool documentation](https://docs.espressif.com/projects/esptool/en/latest/esp32c5/).

## Wireless firmware updates (OTA)

[Espressif Arduino OTA Web Update guide](https://docs.espressif.com/projects/arduino-esp32/en/latest/ota_web_update.html) | [ESP32-C5 OTA API](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c5/api-reference/system/ota.html) | [HTTPS OTA](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c5/api-reference/system/esp_https_ota.html)

A browser link cannot retrofit an OTA receiver into already-running firmware. The current v6.7 bridge's complete source, partition map and OTA capability have not been established. A future compatible firmware must contain the update service, and a verified OTA-capable partition layout must be installed, normally through one initial wired update. The generic Arduino example is a development reference, not a secure production updater.

### Proposed integration: local maintenance mode

- Preserve the existing bridge on TCP 2323 and the working Cardputer firmware. No flash commands on the unauthenticated diagnostic channel.
- Use an explicitly armed, time-limited maintenance mode; authenticated updates with encrypted transport and signed firmware verification.
- Validate the ESP32-C5 target, project identity, supported partition layout, application image size and release signature before activation. Write only the inactive app slot; never upload a merged full-flash image via OTA.
- Use bootloader rollback support where configured and validated. Require Wi-Fi reconnect, bridge PING/VERSION/SELFTEST and command parity before accepting a new image. USB remains the recovery path.
- Keep credentials and recovery dumps private. Do not expose the updater to the internet or forward its ports. See [security notes](../SECURITY.md).

## Acceptance gates (pending)

1. Recover and reproduce the exact working C5 v6.7 source/build and save a tested recovery image.
2. Inspect the installed partition layout; verify two suitable app slots and OTA data. Do not change the deployed partition scheme without a recovery/migration plan.
3. Build and test OTA on a spare reference C5 first. Reject unauthorized, wrong-target, oversized, corrupt and interrupted uploads.
4. Validate successful update, power interruption recovery, rollback, Wi-Fi reconnection and TCP 2323 compatibility.
5. Publish versioned application images, hashes/signatures and compatible build manifests only after validation. A future local web dashboard may link to the authenticated maintenance endpoint.

**No OTA endpoint, downloadable project image, or working wireless flasher is claimed by this page.**
