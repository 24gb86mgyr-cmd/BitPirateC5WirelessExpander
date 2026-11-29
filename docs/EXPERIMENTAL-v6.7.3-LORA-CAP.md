# 6.7.3 — Cap LoRa-1262 isolation experiment (stage 1)

**Historical design record.** Subsequent compile and limited hardware smoke tests are recorded in [v6.7.3 RC1 validation](VALIDATION-v6.7.3-RC1.md). Stage-specific pending statements below describe the original gates, not current test status.

Branch: feature/lora-gnss. Base: 98abe9317e0ebcbb245ae097ec41786603bdd8d8 (6.7.2 RC2). No change to dispatcher, C5, upstream patch or existing firmware. This commit stages a hardware-independent switch policy and mock tests, not a deployable driver. No target compilation or hardware verification yet.

## Source review / attribution

- [Bit Pirate PR #200](https://github.com/geo-tp/ESP32-Bit-Pirate/pull/200), fdufnews, merged 73b51271c83f9f15961df46870db88428b6012ec. The retained patch probes Wire1/Wire for ACK at 0x43, writes whole direction/high-Z/output registers, and logs failures without preventing initialization. It may not distinguish an absent Cap from an I2C fault.
- [M5Stack Cap LoRa-1262](https://docs.m5stack.com/en/cap/Cap_LoRa-1262): SX1262 GPIO mapping SCK40/MISO39/MOSI14/NSS5/RST3/BUSY6/IRQ4; PI4IOE5V6408 P0 controls antenna switch, high enables. Internal I2C SDA8/SCL9. Host GNSS RX15/TX13, 115200 8N1. Cap LoRa868 lacks this expander-controlled switch.
- [M5Stack Arduino example](https://docs.m5stack.com/en/arduino/projects/cap/cap_lora868): uses M5 internal I2C, not arbitrary Wire bus discovery. RadioLib example uses 3.0V TCXO; actual hardware revision and TCXO requirements must be verified before changing Bit Pirate's defaults.
- [PI4IOE5V6408 register map](https://www.diodes.com/datasheet/download/PI4IOE5V6408.pdf): manufacturer nibble A, direction 03h, output 05h, high impedance 07h. Reading 01h may clear reset indication; never write reset/control register.
- [MeshCore-Cardputer-ADV](https://github.com/Stachugit/MeshCore-Cardputer-ADV/tree/e3419573455a6b7e1a48695528cff68f09a090f4), Stachugit; based on MeshCore (Scott Powell / rippleradios.com, MIT) and credited Cap fixes by sosprz. Reviewed variants/m5stack_cardputer/{M5CardputerBoard.h,target.cpp,platformio.ini}. Matches radio and GNSS pins; GNSS uses Serial1 at 115200. Does not provide a verified P0 read-modify-write lifecycle for this Cap; board setup writes entire direction/control registers, including reset bit. Cap-specific config also mixes legacy Cap LoRa868 naming, TCXO values and RadioLib settings. Do not transplant these writes, GPIO46 power assumption, PA profile, PSRAM or BLE flags. No MeshCore code copied.
- [Adversary ADR 0001](https://github.com/Isonimus/adversary/blob/d699b77f83688f39aa830671b431ff8cbfa9e285/adr/0001-shelve-lora-features-keep-gnss.md): SX1262 deselection before SD init is a potential coexistence invariant, not yet proven for this Bit Pirate build. GNSS retained, LoRa RF development shelved. No Adversary code copied.

## Stage 1 policy

Only modify bit P0 via read-modify-write and verify register readback. Require known identity before writes; preload output latch then enable direction/drive. Abort on any failure; attempt verified low-state cleanup; if cleanup cannot be verified, latch CleanupPending and block further enable until successful cleanup. The identity nibble and pin match do not prove actual Cap model; physical opt-in and bus ownership are prerequisites. A readback does not prove physical RF switch continuity. No RF transmission logic added.

## Host tests

```sh
c++ -std=c++11 -Wall -Wextra -Werror -Iexperimental/v673 tests/test_cap_switch.cpp -o /tmp/wexp-cap-switch
/tmp/wexp-cap-switch
c++ -std=c++11 -Wall -Wextra -Werror -Iexperimental/v68 tests/test_v68_policy.cpp -o /tmp/wexp-policy-test
/tmp/wexp-policy-test
```

Mock tests cover pin matching, identity rejection, P1-P7 preservation, success/release, idempotent cleanup, transient failure at each enable transaction, persistent bus fault, readback corruption and cleanup retry. Maintainer executed the Stage 1 C++11 suite four times successfully with -Wall -Wextra -Werror (fa84921). Host assertions are not physical tests.

## Stage 2 integration gates

1. Preserve RC2 application, validated source and full flash images privately. Use a separate source copy. Verify RC2 overlay and upstream LoRaService preimages. Never apply both upstream raw patch and the hardened implementation.
2. Inspect the actual installed M5Unified library API, Cardputer internal bus initialization and pin ownership. Bind only the known internal I2C bus; do not begin/end or remap it independently of keyboard/IMU/audio. Confirm Cap model, P0 behavior, board power and TCXO voltage with official schematic/board revision. No guessed power-pin toggles.
3. Insert opt-in policy into LoRaService after successful bounded SX1262 probe and before enabling the radio. Abort initialization on failed switch setup; propagate error, clean up radio/SPI on all failure paths, verify safe low on release and block re-entry when cleanup is unverified. Do not change generic external radio paths. Ensure no RF operations when setup fails. No automatic transmit. Review SPI ownership and NSS before SD access; don't unconditionally drive shared pins.
4. Cross-compile only; compare size and exact partition layout, preserve the validated dispatcher and C5. Review existing warnings. Stage-2a compile-only overlay and installer are now staged; see [stage 2a notes](EXPERIMENTAL-v6.7.3-STAGE2A.md).
5. On powered-off device attach the correct Cap and antenna. Establish keyboard, display, SD and bridge baseline; with owned equipment in isolated lab test radio initialization/status, then receive-only at appropriate band. Observe switch readback and mode exit; repeat three cycles and confirm SD, keyboard, C5 ping, alias and selftest. Missing Cap and fault handling: use safe simulated failure or power-off removal, no live disconnects. No transmit during this experiment. Power-cycle and restore RC2 if cleanup is uncertain.
6. GNSS separately: bounded receive-only UART probe; valid NMEA checksum required for identification; silence is not proof of absence. Validate pin/UART ownership, release on mode exit, fix age and stale-fix handling. No coordinate publication.

Known limitations: full RC2 standalone/recovery/soak tests pending. No code for GNSS or MeshCore messaging in stage 1. Stage 1 was policy-only; the Stage 2a installer remains compile-only. See RC1 validation for the controlled maintainer tests and outstanding deployment gates.
