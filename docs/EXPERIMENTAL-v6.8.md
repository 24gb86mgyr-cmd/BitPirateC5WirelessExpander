# v6.8 experimental coexistence — not a release

Base: existing v6.6 Cardputer integration (upstream Bit Pirate v1.8 commit `8a91778e25b699c59f34542d8ea8d405fa7e4020`), C5 bridge-safe v6.7. Do not merge into main or publish a binary before acceptance. The public branch contains an incremental overlay, not a complete standalone firmware distribution. Preserve the previously validated checkout and binary separately.

## Changes

- Replace the screen mapping "No wired expander" with "Wireless Expander". The original mode title and renderer are untouched (header clipping is still possible).
- Native Bluetooth mode: `ls` invokes its existing help directory, rather than returning unknown command.
- `c5 link` (or `link` in WEXP): reports local STA association and current in-memory C5 host without opening a socket. It does not assert remote reachability. `c5 ping` checks that separately.
- Optional, explicit `--lora-cap`: backports [upstream PR #200](https://github.com/geo-tp/ESP32-Bit-Pirate/pull/200) by fdufnews, merged into pioarduino at `73b51271c83f9f15961df46870db88428b6012ec`. Three source files, seven hunks; all exact context preimages were checked against v1.8. The upstream change is credited and retained as a separate patch. No original upstream copyright notices removed.
- No C5 changes, no new RF commands, no new auto-connect logic, no Wi-Fi socket held open.

Ordinary upstream mode transitions do not call WiFi.disconnect; releaseMode frees selected local peripherals, and HIZ disableAllProtocols is a stub in this revision. The existing C5 target lives in static RAM across mode transitions. Explicit Wi-Fi reset/disconnect, other network-changing operations, radio coexistence, or reboot can still break connectivity. Do not override deliberate disconnects or promise persistent TCP. Verify each one-shot transaction.

## Install locally

Clone this experimental branch separately, NOT over the upstream checkout.

```sh
git clone -b experimental/v6.8-coexistence --single-branch https://github.com/24gb86mgyr-cmd/BitPirateC5WirelessExpander.git WEXP-v68-experiment
python3 WEXP-v68-experiment/tools/install_v68_experiment.py /path/to/BitPirate-v1.8 --check
python3 WEXP-v68-experiment/tools/install_v68_experiment.py /path/to/BitPirate-v1.8
```

For the independent Cap experiment use a fresh copy of the v6.6 checkout (including .git and the existing patches), repeat the commands with `--lora-cap` appended to both. Do not apply twice to the same checkout. Preserve the known working binary, compile with `python -m platformio run -e cardputer-adv` in the upstream checkout using the existing environment. Upload only after successful compilation. Use the actual Cardputer serial port. No change to C5 or its flash settings. To restore the modified source files use the same script with `--restore`; it checks the after/before hashes before restoring. Rebuild or restore the known working binary.

## Hardware acceptance

Run on both standalone keyboard and USB serial terminal, after connecting in native mode 14. No need to publish SSIDs, MACs, GNSS coordinates or raw discovery data.

1. In WIFI: configure the C5 host if needed; `c5 link`, `c5 ping`. Enter mode 26, confirm both screen lines, then `ping`.
2. Exit to HIZ, `c5 link`, `c5 ping`. Enter mode 13, `ls`, `status`, `scan` (own BLE test peripheral only), `c5 link`, `c5 ping`. Return to mode 26 without reentering host or Wi-Fi credentials. Ping again. Repeat five times. Native BLE discovery is distinct from C5 BLE diagnostics.
3. With the optional Cap patch only: verify exact cap variant, antenna connected, and correct board pin mappings against [M5Stack documentation](https://docs.m5stack.com/en/cap/Cap_LoRa-1262). In mode 24, use configuration and status only initially; upstream PR #200 currently logs I2C write failures rather than making initialization fail closed. Do not transmit until RF-switch enablement has been independently verified and regional radio settings and antenna are correct. For RX validation use your own known-good compatible test peer. GNSS is a separate UART validation, not provided by PR #200.
4. Exit LoRa mode cleanly, `c5 link`, `c5 ping`, then repeat mode transitions. Verify local LoRa initialization/release and bridge reachability. If any operation fails, record redacted errors and stop; no blind resets or repeated flash attempts.
5. Record exact compiler/core/library versions, flash/RAM size, errors and outcomes. Run recovery and endurance tests before considering a merge.

## Status

Existing v6.7 package checks rerun: 56 portable C5 assertions, 4 synthetic installer assertions and 15 mocked adapter assertions passed. These cover the prior package, not this experimental overlay. No ESP32 cross-compilation or hardware testing of the overlay yet. Source-context check for PR #200 is not a build test. Source distribution of the complete baseline remains outstanding. No claim of concurrent operation during a blocking scan or continuous receive; test reachability after returning to the prompt.
