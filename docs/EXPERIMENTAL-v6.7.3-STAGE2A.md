# 6.7.3 Stage 2a — compile-only Cap-1262 driver candidate

**Historical integration record.** The maintainer subsequently cross-compiled this exact overlay and performed controlled SD-removed hardware smoke tests. See [v6.7.3 RC1 validation](VALIDATION-v6.7.3-RC1.md) for actual results; this installer remains compile-only and is not general deployment approval.

Base: RC2 main 98abe9317e0ebcbb245ae097ec41786603bdd8d8. Stage 1 fa84921936dce21ba1f8feff9816740fd670ef04 passed four local C++11 fault-injection runs with warnings treated as errors. Maintainer confirmed both upstream LoRa source hashes and M5Unified 0.3.0 API, and copied the validated source into the disposable workspace.

This overlay deliberately targets an explicitly selected Cardputer ADV + U214 Cap test build. For that build only, it requires the exact Cap pin map, checks the existing M5 internal I2C bus mapping and expander identity, requires the 3.0 V TCXO profile used in M5Stack's published example, then performs the existing bounded radio probe and verified P0 enable before library initialization. It does not initialize/remap/end I2C, toggle board power, or import any other radio driver. It rejects send/continuous-wave calls through LoRaService for the Cardputer ADV test image; other upstream board builds retain their original paths. No claim that this disables every possible radio path elsewhere in the firmware.

The pinned SX126x library can fail after configuring GPIO/task resources. This overlay calls its uninit on failed hardware initialization (only after SPI injection), disables the switch on failure and mode release, retains cleanup-pending state until verified, and leaves Cap NSS high after LoRa release. Existing dispatcher and C5 are unchanged.

Errors: -140 wrong pin map; -141 internal I2C identity/bus unavailable; -142 switch transaction failed with verified cleanup; -143 cleanup not verified; -144 explicit 3.0 V profile required; -145 receive-only service. Controller prints generic numeric error on setup; release-error presentation remains to be improved.

## Compile-only procedure

Run from the repository root with Python 3:
```sh
python3 tools/install_v673_cap.py ../BitPirate-v1.8-v673-lora --check
python3 tools/install_v673_cap.py ../BitPirate-v1.8-v673-lora --apply
cd ../BitPirate-v1.8-v673-lora
source ~/.venvs/bitpirate/bin/activate
python -m platformio run -e cardputer-adv
```

The installer checks exact upstream LoRa/service/library fingerprints, four RC2 dispatcher/policy/parser files, and installed API declarations before writing only the two LoRa service files and new policy header. It refuses other checkout names, preexisting overlay or backup. Keep the original RC2 workspace and binary. The compile result is not deployment approval.

## Remaining release gates

- Stage 1 tests do not test integration. Subsequent target build and limited physical tests passed; see RC1 validation.
- The checked internal I2C path succeeded during maintainer initialization; other configurations may differ. Do not independently reinitialize it. Physical Cap model, board revision, 3.0 V TCXO assumption and antenna attachment must be checked before deployment.
- Shared SPI with SD is unresolved. Existing SdService uses the same global SPI, and dispatcher does not guarantee that every previous SPI user was released. NSS high after LoRa release is not sufficient to guarantee safe boot/mount or ownership. Controlled SD-removed Cap smoke tests have been completed by the maintainer; an explicit bus ownership plan is still required before SD coexistence or broader deployment. Do not change other mode behavior or claim SD coexistence yet.
- Library Radio.Init/Sleep and BUSY handling are not all checked-return APIs; real radio behavior must be validated. No automatic TX; only later receive-only testing on owned equipment. GNSS deferred. No binaries published.

Sources: [M5Stack Cap U214](https://docs.m5stack.com/en/cap/Cap_LoRa-1262), [M5Stack example](https://docs.m5stack.com/en/arduino/projects/cap/cap_lora868), [pinned upstream LoRaService](https://github.com/geo-tp/ESP32-Bit-Pirate/blob/8a91778e25b699c59f34542d8ea8d405fa7e4020/src/Services/LoRaService.cpp), [pinned SX126x board library](https://github.com/geo-tp/ESP32-Bit-Pirate/blob/8a91778e25b699c59f34542d8ea8d405fa7e4020/lib/SX126x-Arduino/src/boards/mcu/board.cpp). Derived LoRaService files retain upstream MIT license in this directory. See stage 1 review for attribution.
