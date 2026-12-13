<div align="center">

<img src="assets/wexp-dashboard.svg" alt="Night Heron Wireless Expander: local control, remote radio, and independent firmware maintenance" width="100%">

# BitPirate C5 Wireless Expander

**A wireless coprocessor for the Cardputer ADV.**

<img alt="Development candidate v6.7" src="https://img.shields.io/badge/C5-v6.7_candidate-31e6b0?style=flat-square">
<img alt="BitPirate v1.8" src="https://img.shields.io/badge/BitPirate-v1.8-62b7ff?style=flat-square">
<img alt="Mode 26 hardware validated" src="https://img.shields.io/badge/Mode_26-hardware_validated-31e6b0?style=flat-square">
<img alt="MIT license" src="https://img.shields.io/badge/license-MIT-8899aa?style=flat-square">

[Start here](#field-lab--start-here) · [Firmware center](docs/FIRMWARE-UPDATE.md) · [Hardware](#hardware-and-setup) · [Commands](#commands) · [Validation](docs/VALIDATION.md) · [Changelog](CHANGELOG.md)

</div>

> **Protect the control plane first. Expand the capabilities second.**

An independent experimental extension for [ESP32 Bit Pirate](https://github.com/geo-tp/ESP32-Bit-Pirate), designed to let an M5Stack Cardputer ADV access an ESP32-C5 over a trusted local network while retaining its existing peripheral hardware.

**Development milestone: v6.7.3 RC1 — hardware-tested experimental Cap LoRa-1262 overlay with unchanged v6.7 C5 (November 28, 2026).** Three successful radio initializations and receive-session lifecycle tests with the microSD removed; C5 bridge regression passed. No known-signal reception or SD coexistence claim. See [6.7.3 RC1 validation](docs/VALIDATION-v6.7.3-RC1.md) and [6.7.2 RC2 recovery baseline](docs/VALIDATION-v6.7.2-RC2.md). Runtime banner remains v6.8 experimental. Not a stable or standalone firmware release.

**v6.9 experimental (documentation + compile-scoped scaffold, no build, no hardware, December 12, 2026):** corrects the record on Zigbee/Thread — the C5 already on this board has a native 802.15.4 radio, so no second chip is needed. Adds a gated, opt-in `ZB STATUS`/`ZB SCAN` scaffold behind `NH_ZIGBEE_EXPERIMENTAL`; the default build is unaffected. See [v6.9 proposal](docs/EXPERIMENTAL-v6.9-ZIGBEE-THREAD.md) and its [pending validation checklist](docs/VALIDATION-v6.9-PENDING.md).

```text
24. LORA
25. EXPANDER
26. WIRELESS EXPANDER

Mode Number > 26
Mode changed to WIRELESS EXPANDER

WEXP> host 192.168.1.50
C5 host set: 192.168.1.50
WEXP> ping
[C5]
PONG FROM ESP32-C5
[C5 response complete]
```

The address above is illustrative. Use the private IPv4 address of your own C5.

## Field lab / start here

| 01 / OPERATE | 02 / MAINTAIN | 03 / DEVELOP |
| :--- | :--- | :--- |
| [Architecture](#architecture) · [Commands](#commands) | [Firmware update center](docs/FIRMWARE-UPDATE.md) · [Build notes](docs/BUILD.md) | [Compatibility](docs/COMPATIBILITY.md) · [Protocol](docs/PROTOCOL.md) |
| [Hardware setup](#hardware-and-setup) | [USB browser flasher (Espressif)](https://espressif.github.io/esptool-js/) | [Validation](docs/VALIDATION.md) · [Security](SECURITY.md) |

### Firmware maintenance

<img src="assets/firmware-paths.svg" alt="Two maintenance routes: USB recovery and a proposed authenticated wireless OTA workflow" width="100%">

| Route | Readiness | Open |
| :--- | :--- | :--- |
| USB serial recovery | Documented; verified project binary required | [Espressif USB flasher](https://espressif.github.io/esptool-js/) |
| Wireless OTA | Development and validation required | [OTA design and prerequisites](docs/FIRMWARE-UPDATE.md) |
| Night Heron dashboard | Static local HTML; no upload service | [Download HTML](https://raw.githubusercontent.com/24gb86mgyr-cmd/BitPirateC5WirelessExpander/main/docs/firmware-center.html) |
| Firmware releases | No project release binary published at time of writing | [Release index](https://github.com/24gb86mgyr-cmd/BitPirateC5WirelessExpander/releases) |

For the interactive dashboard, save the HTML file locally and open it in your browser. GitHub's file preview shows source; GitHub Pages hosting is not configured by this change. The USB utility is not wireless. Do not attempt to upload an experimental build to the working bridge.

## Architecture

<img src="assets/wexp-architecture.svg" alt="Cardputer ESP32-S3 terminal communicates over TCP port 2323 with ESP32-C5 diagnostics." width="100%">

The original wired EXPANDER remains mode 25. Mode 26 adds a wireless route rather than replacing upstream drivers. The S3 owns the terminal; the C5 executes supported one-shot diagnostic requests. Global `c5` shortcuts remain available outside WEXP.

## Design principles

| **Keep local hardware** | **Protect the bridge** | **Extend independently** |
| :--- | :--- | :--- |
| No additional inter-board wiring; original wired mode 25 retained. | Keep link-breaking remote operations out of the framed route. Bridge lock is not authentication. | Upgrade C5 diagnostic commands without reflashing the Cardputer when the protocol is unchanged. |

## Verified on hardware — v6.6 / C5 v6.5

| Function | Result |
| --- | --- |
| Mode 26 selection and WEXP prompt | Pass |
| Integrated help, mode switching, exit to HIZ | Pass |
| C5 host configuration, PING, VERSION | Pass |
| Uppercase and lowercase VERSION | Pass |
| 2.4 GHz and 5 GHz discovery | Pass |
| Weather API requests | 3 successful queries |
| C5 internal self-test | 15/15 |
| Unsupported command rejection | Pass |

See [validation notes](docs/VALIDATION.md) for scope and remaining gaps. These results are a development milestone, not exhaustive regression or endurance testing.

## v6.7.2 RC2: native dispatcher integration

The [experimental overlay](docs/EXPERIMENTAL-v6.8.md) integrates C5 requests with the existing native command parser. Repeat, command chaining, aliases, list flags, link status and sequential Bluetooth/WEXP transitions have been demonstrated on hardware. The overlay requires the validated v6.6 source checkout; it is not a standalone firmware distribution.

## v6.7: bridge-safe expansion

Mode 25 compatibility is being expanded without replacing the wireless transport or relaxing the bridge lock. The existing Cardputer image does not require another flash for this C5-side upgrade.

- New `ls` / `commands` inventory and Wi-Fi help.
- Flexible band-selection syntax, CSV scan aliases and channel filtering.
- Wi-Fi-prefixed network, DNS, TCP and HTTP diagnostic commands.
- Local IPv4 and MAC classification (not geolocation or vendor lookup).
- No additional Zigbee dependency, partition change or Wi-Fi configuration operation.

The new inventory was returned successfully through WEXP on physical hardware. The candidate package passed 75 host-side assertions; the remaining individual command tests are documented in [validation notes](docs/VALIDATION.md). See [mode 25 compatibility](docs/COMPATIBILITY.md) for the scope and safety boundaries.

## Hardware and setup

### Reference hardware — ESP32-C5 DevKitC-1 N8R8

<img src="assets/esp32-c5-n8r8.jpg" alt="DOIT ESP32-C5 DevKitC-1 N8R8, HW-983 development board with two USB-C connectors and an integrated PCB antenna" width="260">

*Reference image: cropped from the supplied retailer product listing. Board markings: DOIT ESPC5-32, HW-983. Image is for hardware identification, not a pinout.*

| Specification | Reference configuration |
| --- | --- |
| Board | ESP32-C5 DevKitC-1 N8R8 (DOIT/HW-983 variant shown) |
| Processor | 32-bit RISC-V, up to 240 MHz |
| Flash | 8 MB (N8) |
| PSRAM | 8 MB (R8) |
| Wi-Fi | 2.4 GHz and 5 GHz, Wi-Fi 6 (802.11ax) |
| Bluetooth | Bluetooth LE 5 |
| IEEE 802.15.4 | Zigbee / Thread capable |
| Antenna | Integrated PCB antenna |
| USB | Dual USB-C: USB-to-UART and native USB |

The board-specific memory specifications are taken from the supplied listing and are consistent with Espressif's official N8R8 configuration. Exact module, memory initialization and pin assignments on third-party boards may differ. The flash and PSRAM capacities are hardware specifications, not a claim that all memory is available to the firmware.

**Firmware validation scope:** dual-band discovery was demonstrated on C5 v6.5; v6.7 regression is pending. BLE functionality and Zigbee/Thread coexistence have not been fully hardware-validated. Zigbee remains disabled in the bridge-safe build. Advertised radio support does not imply simultaneous operation or full implementation in Wireless Expander.

### Host and deployment

- M5Stack Cardputer ADV (ESP32-S3), BitPirate v1.8 with native Mode 26 integration.
- ESP32-C5 N8R8 development board with independent power.
- A trusted LAN permitting communication between the two boards; no additional inter-board signal wiring or soldering required.
- Optional existing LoRa-1262/GNSS Cap: experimental LoRa initialization and sequential WEXP coexistence demonstrated with SD removed; GNSS, RF packet reception and SD coexistence pending.

**Flashing note:** the reference C5 was successfully programmed via the USB-to-UART USB-C connector rather than the native USB connector. Preserve the known working Arduino settings, including partition configuration and Zigbee Mode Disabled. Do not infer PSRAM stability from its advertised capacity.

Hardware reference: [Espressif ESP32-C5-DevKitC-1 user guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c5/esp32-c5-devkitc-1/user_guide.html) and [ESP32-C5 platform specifications](https://docs.espressif.com/projects/esp-techpedia/en/latest/esp-friends/get-started/board-selection.html).

See [build and installation notes](docs/BUILD.md), [protocol](docs/PROTOCOL.md), and [security limitations](SECURITY.md). The C5 sketch and exact installers are being staged for publication; do not assume the repository is flash-ready until the complete source package has been committed.

## Commands

From mode 14 (WIFI), connect to the LAN. Enter `mode wexp` or select 26 from the mode menu.

| Command | Purpose |
| --- | --- |
| `help` | Local WEXP help |
| `host <IPv4>` | Configure C5 address until reboot |
| `host` | Display configured address |
| `ping` | Test remote bridge |
| `version` | Retrieve C5 firmware version |
| `info` | Retrieve C5 system information |
| `commands` / `ls` (v6.7) | List remote command inventory |
| `wifi scan24` / `wifi scan5` | Band-specific discovery |
| `dns example.com` | DNS resolution |
| `4cast <ZIP>` | Weather lookup |
| `selftest` | C5 internal diagnostics |
| `exit` | Return to HIZ |

Use only networks and equipment you own or are authorized to test. On v6.7, `wifi scan 5` and `wifi scan5` are supported aliases; hardware testing of the new spelling is pending. The older C5 v6.5 requires `wifi scan5`.

## Roadmap

- [x] v6.5: framed wireless transport
- [x] v6.6: native mode 26 and physical-device validation
- [x] v6.7: expanded command inventory demonstrated on hardware; 75 host-side assertions passed
- [x] v6.7.2 RC2: native dispatcher hardware smoke tests
- [x] v6.7.3 RC1: experimental Cap initialization, receive lifecycle and sequential WEXP regression
- [ ] Cap profile, cleanup diagnostics, SD/SPI ownership and known-signal reception
- [ ] GNSS integration
- [ ] Complete regression, endurance testing and source publication
- [ ] Persistent host configuration and usability improvements
- [ ] Client lifecycle recovery, bounded operations and authentication
- [ ] Isolated Zigbee discovery/coexistence experiment (not enabled by default)
- [ ] Documented public beta
- [ ] Discuss upstream integration with geo-tp

## Attribution and license

Built independently on [geo-tp/ESP32-Bit-Pirate](https://github.com/geo-tp/ESP32-Bit-Pirate/tree/v1.8). Inspired by the [ESP32 Bus Expander](https://github.com/geo-tp/ESP32-Bus-Expander). Thanks to geo-tp, the upstream contributors, M5Stack and Espressif. This project is not endorsed by or affiliated with those projects or companies.

Project license: [MIT](LICENSE). Upstream license notices must be retained when distributing derived code.
