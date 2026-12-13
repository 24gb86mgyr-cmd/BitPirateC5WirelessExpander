# v6.9 experimental: Zigbee/Thread diagnostics on the existing C5

**Status: documentation and compile-scoped source only. Not built, not flashed, not hardware-tested in this session. Runtime banner is unchanged until a maintainer accepts a hardware validation pass.**

## Correction to the record

`docs/COMPATIBILITY.md` currently lists "Zigbee/802.15.4 discovery" as a separate experiment, disabled, with no path named. That line was written on the (incorrect) assumption that 802.15.4 would need a second board. It does not.

The physical chip already on this board — ESP32-C5 — integrates a native IEEE 802.15.4 subsystem alongside its dual-band Wi-Fi 6 and BLE 5 radios. Espressif's own product page states the C5 "supports Bluetooth 5 (LE), Zigbee, and Thread" via "an IEEE Standard 802.15.4 subsystem that integrates PHY and MAC layers," and the WROOM-1/MINI-1 module datasheets list it explicitly: IEEE 802.15.4-2015, OQPSK PHY in the 2.4 GHz band, 250 kbps, Thread 1.4, Zigbee 3.0.

Espressif's ESP-Zigbee-SDK (v2.x) lists `esp32c5` as a supported build target directly (`idf.py --preview set-target esp32c5`), and Seeed has published a C5-specific quickstart for both the ESP-IDF and Arduino paths. So: **no second board, no companion chip, no new wiring.** The same C5 that runs the validated v6.7 bridge can also run Zigbee/Thread — just not both the production bridge and an experimental radio stack in the same binary without staging, which is what this document proposes.

## Why this is staged separately rather than added to v6.7

Three honest reasons, not formality for its own sake:

1. **RF coexistence.** The C5's 802.15.4 radio shares the same 2.4 GHz front-end as its Wi-Fi and BLE radios (Espressif's own coexistence documentation confirms this three-way sharing). Running a Zigbee/Thread radio role at the same time as the bridge's Wi-Fi TCP server is a real scheduling interaction, not a theoretical one, and it needs its own validation pass — exactly the kind of regression this project already gates on before accepting a radio change.
2. **SDK footprint.** `esp-zigbee-lib`/`esp-zboss-lib` are large pre-built libraries pulled in via the ESP Registry. Linking them into the validated v6.7 image changes its flash layout and binary size for every user, whether or not they want Zigbee.
3. **Arduino API maturity.** The Arduino Zigbee wrapper (`Zigbee.h`) is built and actively maintained for ESP32-C6 and ESP32-H2 as "standalone nodes." Its exact current API surface for the C5 variant should be checked against the version of `arduino-esp32` this project pins before writing calls against it — I have not compiled this scaffold, so method names in `experimental/v69/ZigbeeDiagnostics.h` are written against the stable ESP-Zigbee-SDK v2.x shape documented by Espressif, with a note at each uncertain call site to verify against the installed library version's own examples before building.

## Scope of this experiment

Matches the project's existing "protect the control plane first" principle:

- **In scope:** `ZB STATUS` (radio/stack state, role, join state if any) and `ZB SCAN` (passive 802.15.4/Zigbee beacon scan, read-only). Both are one-shot, framed, allowlisted diagnostic commands — same shape as the existing `C5 PING`/`C5 STATUS` family.
- **Out of scope for this pass:** joining a network, pairing, endpoint emulation, Thread Border Router role, any Wi-Fi/BLE/802.15.4 coexistence tuning. These stay "deferred" in `docs/COMPATIBILITY.md` until STATUS/SCAN have a real hardware validation record.
- **Build-time only, not default-on.** Everything lives behind `#ifdef NH_ZIGBEE_EXPERIMENTAL`, so the validated v6.7 build is byte-for-byte unaffected unless a maintainer opts in.

## Integration point (why this isn't an island)

This is the first piece of a three-part change set, cross-referenced in the companion repos:

- **Here (C5):** the new allowlisted commands below.
- **Night-Heron (Cardputer ADV, `ZbPeer.h`):** a passive, read-only status mirror modeled exactly on the existing `C5Peer.h` VERSION-observation pattern — observes `ZB STATUS` output the same bounded, non-authenticating way `C5Peer` observes the version banner. Not wired into `main.cpp` yet; that's a separate, hardware-reviewed step once this experiment has a validation record.
- **Lab (`lab/sync/zigbee-thread.html`):** a real round trip — Lab → USB → Cardputer → WEXP → this C5 build — not a mockup, clearly labeled as calling an experimental, not-yet-accepted command.

## Commands added to the allowlist (experimental build only)

| Command | Behavior |
| --- | --- |
| `ZB STATUS` | Reports whether the Zigbee/802.15.4 stack initialized, current role (none/coordinator), and basic radio readiness. No network join attempted. |
| `ZB SCAN` | One passive 802.15.4 channel scan (2.4 GHz, channels 11–26), reporting observed PAN IDs/channels only. No association, no pairing. |

Both follow the existing `PROTOCOL.md` framing (`@C5 BEGIN <id>` / `@C5 END <id>`, 45-second response deadline, 64 KiB cap) and both are added to `allowedC5()` / `scopedDiagnostic()`'s *equivalent* on the C5 side only when `NH_ZIGBEE_EXPERIMENTAL` is defined — the Night-Heron-side allowlist is unchanged until the S3 adapter itself is updated to pass these two verbs through, which is also gated behind review.

## What "accepted" would require

Before this graduates out of `experimental/`, matching the project's own bar for v6.7.2/v6.7.3:

- A successful target build with `NH_ZIGBEE_EXPERIMENTAL` both on and off (off must reproduce the current v6.7 binary).
- Hardware run of `ZB STATUS` and `ZB SCAN` with the bridge's existing TCP server concurrently live, confirming no observed impact on `PING`/`VERSION`/existing WEXP command latency or the documented intermittent-stall behavior.
- A `docs/VALIDATION-v6.9-*.md` record in the same style as the existing v6.7.2/v6.7.3 ones.

None of that happened in this session — there is no device attached here. This document and the scaffold in `experimental/v69/` are a reviewable starting point, not a claim of hardware readiness.
