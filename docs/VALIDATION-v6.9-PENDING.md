# v6.9 Zigbee/Thread experimental — validation record (pending)

Status: **not started.** No device was attached in the session that wrote this scaffold. This file is the checklist the project's own precedent (v6.7.2 RC2, v6.7.3 RC1) expects before anything here moves out of `experimental/`. Fill in results against each line as they're actually run; leave unrun lines marked `PENDING` rather than removing them.

## Build

- [ ] `NH_ZIGBEE_EXPERIMENTAL` undefined: target build byte-identical to the current validated v6.7 image. PENDING
- [ ] `NH_ZIGBEE_EXPERIMENTAL` defined: target build succeeds, flash size recorded. PENDING
- [ ] Exact `esp-zigbee-lib` / `esp-zboss-lib` versions pinned in `idf_component.yml` recorded here once chosen. PENDING

## Hardware — radio init

- [ ] `ZB STATUS` reports `READY` after `begin()` with no network join. PENDING
- [ ] No reset or brownout observed during 802.15.4 radio init. PENDING

## Hardware — coexistence (the real open question)

- [ ] `C5 PING` / `C5 VERSION` latency with the Zigbee stack initialized vs. not initialized, same conditions. PENDING
- [ ] Existing WEXP bridge TCP server remains reachable and responsive during a `ZB SCAN`. PENDING
- [ ] 20/20 consecutive `PING` round trips with Zigbee stack initialized (compare to the existing 20/20 baseline in `docs/VALIDATION.md`). PENDING
- [ ] Any change to the documented intermittent session-stall behavior, in either direction. PENDING

## Hardware — scan

- [ ] `ZB SCAN` completes within the 45-second response deadline. PENDING
- [ ] Reported channel/PAN ID data matches a known reference Zigbee network in range, if one is available for the test. PENDING
- [ ] Scan makes no association attempt (verified by the absence of any join/association log line). PENDING

## Sign-off

Not signed off. No claim of hardware readiness is made by this scaffold or by `docs/EXPERIMENTAL-v6.9-ZIGBEE-THREAD.md`.
