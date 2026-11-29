# v6.8 dispatcher experiment

**Hardware-tested candidate, now designated 6.7.2 RC2. Not a stable release.** See [hardware validation](VALIDATION-v6.7.2-RC2.md). The tested binary retains the v6.8 experimental version string. Supersedes the first experimental installer. Main and C5 firmware remain unchanged. Base: the existing v6.6 S3 Mode 26 integration on exact upstream v1.8 commit `8a91778e25b699c59f34542d8ea8d405fa7e4020`; C5 v6.7 bridge-safe.

## Scope

- Top-level aliases, upstream `||` and `repeat` parse before the C5 route. Raw command text is carried through TerminalCommand, so C5 keywords and argument case survive upstream autocorrection. Aliases are expanded at the top level as upstream does, not recursively in individual segments. Pipeline grammar remains upstream (not quote-aware); do not include literal `||` in payloads. Execute small batches, not hundreds of blocking operations.
- Native mode and remote commands stay distinct. In WEXP, bare diagnostics still route to C5; explicit `c5` works in other modes. `mode`, `help`, `alias` and `repeat` remain local. Bare `exit` invokes normal transition to HIZ (not a hardware reset).
- `ls` current command reference (in WEXP remote inventory; HIZ lists all); `ls -l` descriptive local reference plus remote inventory in WEXP; `ls -a`, `ls -al`, `ls -la` all local help sections; `ls -v` S3 build identification plus remote version in WEXP. Flags are case-insensitive. Unsupported flags return usage. No filesystem semantics.
- C5 route and new keywords use case-insensitive matching while preserving arguments, native P/p, and upstream native subcommand semantics. No blanket lowercasing of payloads or credentials.
- Display label now Wireless Expander; renderer unchanged. `c5 link` reports local Wi-Fi association and configured host. `c5 host` reads current in-memory configuration; set address only once per boot or when it changes. PING establishes actual reachability.
- Optional Cap backport: [merged upstream PR #200](https://github.com/geo-tp/ESP32-Bit-Pirate/pull/200), fdufnews, merge 73b51271c83f9f15961df46870db88428b6012ec. Seven patch hunks matched exact v1.8 context earlier. No GNSS implementation in this patch. Do not transmit until antenna and RF-switch functionality are independently verified; upstream I2C write failure does not currently fail closed.
- No new C5 operations, radio features, socket lifecycle changes or bridge-lock modifications. Upstream repeat can allocate many command objects; raw field adds memory overhead, so measure heap and build size before accepting. Full baseline source distribution still outstanding.

## Build

Use a fresh copy of the validated v6.6 checkout (including .git and previous Mode 26 modifications). Retain its original flashable binary separately. Clone this branch or pull it in the existing WEXP-v68-experiment clone. Use the same Python/PlatformIO environment as the validated build.

```sh
python3 WEXP-v68-experiment/tools/install_v68_experiment.py /path/to/BitPirate-v1.8 --check
python3 WEXP-v68-experiment/tools/install_v68_experiment.py /path/to/BitPirate-v1.8
```

Then in that checkout: `python -m platformio run -e cardputer-adv`. Inspect flash/RAM usage and compiler output before upload. Do not apply twice. Restore with `--restore` or use known working binary. Optional `--lora-cap` on both check/apply in a separate fresh copy only after base dispatcher acceptance.

## Host verification

```sh
c++ -std=c++11 -Wall -Wextra -Werror -Iexperimental/v68 tests/test_v68_policy.cpp -o /tmp/wexp-policy-test
/tmp/wexp-policy-test
```

The maintainer executed the 28 pure C++ policy assertions twice successfully, then passed exact installer preflight and compiled the Cardputer ADV target. Earlier v6.7 portable checks are historical and were not rerun in this validation cycle. See the linked hardware validation report for actual runtime results and limitations. Derived source files preserve upstream code and notices; see upstream MIT license.

## Acceptance: USB serial, then standalone

After Wi-Fi mode 14 connects and host is set if needed, run each test separately:

```text
c5 host
c5 ping
c5 version || c5 memory || c5 ping
repeat 3 c5 ping
alias
```

Alias prompt: command `c5 version || c5 ping`, name `bridgecheck`. Run `bridgecheck`. Verify two separate completed response frames. In WEXP: `ls`, `ls -Al`, `ls -v`, `ls -x`, `repeat 3 c5 ping`, `ping || version`, `exit`. Test `repeat 3 hex 255` from HIZ, native mode selection, P/p preservation via source tests (avoid changing pins unnecessarily), and UART `ls` and `exit` only on safe hardware configuration. Check C5 PONG after each test. Verify standalone and USB serial; no forced Wi-Fi reconnection.

For BLE stability use owned test peripherals on isolated lab network. Run `c5 memory`, then `c5 ble scan`, `c5 memory`, `c5 ping` three times; record only heap figures and completion counts, not third-party addresses. Compare repeated scans and minimum free heap; a first-use drop is not proof of a leak. Validate local Mode 13 scan and C5 ping afterward. Record version, uptime, bridge status, and selftest. Do not claim concurrent operation while blocked in a scan.

After dispatcher acceptance, test optional Cap patch independently: verify correct pin mapping, antenna attached, initialization/status only, RF switch state, RX on own compatible test peer, mode release and return to WEXP. GNSS UART validation separately. No TX before safety prerequisites. Roll back if any failure. Do not merge before hardware regression, repeated PING, recovery, memory and endurance checks.
