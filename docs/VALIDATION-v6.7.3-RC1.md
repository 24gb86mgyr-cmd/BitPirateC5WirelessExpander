# v6.7.3 RC1 — hardware smoke-test record

Date: 2026-11-28 (maintainer local time). Tested overlay commit: 9c475d81ad2230c75ec83830129af55354e53271. Previous dispatcher baseline: 98abe9317e0ebcbb245ae097ec41786603bdd8d8. Upstream Bit Pirate v1.8 checkout: 8a91778e25b699c59f34542d8ea8d405fa7e4020.

Experimental Cap-specific development checkpoint, not a stable release or standalone flashable distribution. The installer remains a compile-only staging tool. Dispatcher and C5 firmware are unchanged. No binaries, private logs or network configuration are published.

## Recorded evidence

- Four successful C++11 switch-policy/fault-injection runs with -Wall -Wextra -Werror.
- Exact source preimages and installer preflight passed; maintainer applied overlay in separate RC2-derived workspace.
- Cardputer ADV target compiled and linked. M5Unified 0.3.0, M5Cardputer 1.1.1, Arduino 3.3.7, SX126x-Arduino 2.0.32. Existing build warnings remain.
- Actual application image: 3,984,560 bytes, ESP32-S3, 8 MB flash, DIO, 80 MHz, valid checksum and embedded image validation hash. Partition table unchanged from RC2; 4,194,304-byte app partition, 209,744 bytes spare. Image grew 384 bytes over RC2.
- Before Cap test, Wi-Fi and bridge smoke tests succeeded, including 20 consecutive PONG responses and C5 selftest 15/15. Runtime banner remains v6.8 experimental; observed new -144 guard subsequently confirms candidate code is running.
- Cap test with microSD removed per test procedure: default 1.8 V TCXO rejected with -144; manually selected 3.0 V profile and 915 MHz receive-only test configuration. Three successful SX1262 initializations (including two reinitializations), two expected default-profile rejections, three completed receive sessions with zero packets, zero errors and zero drops. Third successful initialization followed by direct mode exit, not another RX session.
- C5 remained reachable following LoRa exits, retained configured host across subsequent mode transitions and returned 15/15 selftests. Post-first-cycle repeat 20 c5 ping returned 20 PONGs. Explicit c5 commands work in HIZ. C5 free heap samples: 71756, 72280, 68656, 71760, 71504 bytes; minimum reported 28688 throughout. No progressive decline demonstrated; not proof of leak-free operation.
- Malformed/fragmented input appeared at end of transcript, including earlier output re-entered at HIZ prompt; valid commands subsequently succeeded without apparent restart. Paste/serial feedback is a hypothesis, not a confirmed cause.
- Maintainer reported local RC1 preservation complete. Archive checksum and copied workspace not independently inspected; RC2 remains recovery baseline.

## Remaining gates

- Actual RF packet reception from known compatible owned equipment, independent switch cleanup/readback visibility, real RF continuity and absence/fault tests remain unverified. Successful initialization indicates checked software paths passed, not measured RF performance.
- SD/SPI ownership, boot and mount coexistence not tested. Keep SD removed for controlled Cap testing. No live cap swaps. Do not distribute or deploy as a general-purpose image.
- S3 runtime heap, longer endurance, physical standalone input and recovery verification remain outstanding. C5 heap is not S3 heap.
- Numeric mode shortcut m 24 rejected; menu selection and mode lora work. TCXO profile resets on reentry. Help still lists TX operations despite service-level send/CW restrictions; do not use transmit paths. No global RF-disable guarantee.
- No GNSS integration, no public firmware release, no change to C5 or dispatcher. Next: isolated stability/usability work, SPI ownership and then GNSS.

See [Stage 1](EXPERIMENTAL-v6.7.3-LORA-CAP.md) and [Stage 2a](EXPERIMENTAL-v6.7.3-STAGE2A.md) for implementation and source attribution.
