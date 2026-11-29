# Wireless Expander 6.7.2 RC2 — hardware validation

Date: 2026-11-28. Hardware-tested development candidate; not a public stable release.

## Provenance

- Tested overlay commit: `bdc40c0f1559b6b4a1ed8c05fa1d88521632fc7c`.
- S3: Cardputer ADV, Bit Pirate v1.8 with native Mode 26.
- C5: independently powered headless companion, reporting `v6.7-bridge-safe-candidate`; unchanged during this cycle.
- 6.7.2 RC2 is the archival designation for the tested S3 binary, which still reports v6.8 experimental. No source or binary modification is required merely to assign this label.
- Local preflight matched the exact v6.6 checkout. PlatformIO Core 6.2.0, cardputer-adv target, successful build in 231.60 s. Reported image size 3,984,035 bytes (binary padding may differ); static RAM 88,868 bytes. Dedicated IRAM reported 100% allocated; actual application partition capacity must be checked independently of the whole-chip size report.
- Verified prior recovery baseline: two independently named full 8 MiB reads matched byte for byte; SHA-256 verification passed; original application image of 3,982,000 bytes matched flash at 0x10000. Physical restoration not exercised. Keep full flash dumps private; they may contain credentials.

## Observed tests

| Test | Result |
| --- | --- |
| Exact installer preflight (without optional Cap patch) | Pass |
| Host C++ policy assertions | 28/28, executed twice by maintainer |
| Target compile/link | Pass, warnings present |
| Boot and Mode 26 entry | Pass |
| Saved Wi-Fi connection and host retained within boot | Pass |
| Local `c5 link` and remote status/version | Pass |
| `repeat 3 c5 ping` in WEXP | 3/3 |
| `repeat 20 c5 ping` in HIZ | 20/20 |
| `c5 version || c5 memory || c5 ping` | Three completed responses |
| Native alias `c5check` containing the above chain | Pass after correcting prompt input |
| Uppercase `C5 VERSION` and `MODE WEXP` | Pass |
| `ls -Al`, `ls -v`, HIZ `ls` and `ls -l` | Pass |
| WEXP exit to HIZ, C5 ping from HIZ | Pass |
| Native S3 Bluetooth scan, then C5 ping in Bluetooth mode, return to WEXP | Pass; sequential, not simultaneous |
| C5 internal selftest | 15/15 |

C5 free heap samples in order: 70,468; 68,888; 68,656; 68,640; 68,000; 69,188; 70,232 bytes. Recorded minimum free heap remained 28,688 bytes. Recovery toward initial free heap weakens but does not exclude a leak; this is not a controlled soak test. S3 heap measurements are pending. No crash or reset observed in the supplied runtime session.

## Release gates and limitations

- Serial input occasionally concatenated adjacent commands. Malformed inputs were rejected and subsequent valid commands completed. Root cause unconfirmed; retest USB and standalone keyboard separately.
- Native alias corrected by entering values only, without prompt labels. No claim of recursive aliases, quote-aware chaining or general case-insensitivity for native commands. Native P/p remain distinct.
- Compiler macro redefinition warnings (keyboard constants, USB mode, color and GPIO definitions) remain to be investigated against the validated baseline.
- Host address remains RAM-only, and one-shot requests are synchronous. Aggregate repeat deadline/cancellation and longer endurance tests remain outstanding.
- Optional LoRa Cap patch was not selected. GNSS, Cap functionality, repeated remote BLE tests, Launcher installation, and physical recovery remain unverified.
- Trusted isolated LAN only; no authentication or encryption added. Do not expose the bridge to untrusted networks. No additional C5 radio functionality or transport changes in this overlay.
- Source overlay depends on an existing validated v6.6 checkout; complete reproducible baseline distribution remains outstanding. No device binary or raw terminal log is published here.

## Merge recommendation

Accept as an experimental development milestone, not a stable release. Preserve the exact tested overlay commit, retain the local binary and source snapshot, and keep subsequent fixes isolated. Do not treat an archive label as a rebuilt or reflashed version.
