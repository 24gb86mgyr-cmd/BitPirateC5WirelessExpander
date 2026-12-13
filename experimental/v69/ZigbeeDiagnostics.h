#pragma once
// v6.9 EXPERIMENTAL — Zigbee/Thread (802.15.4) status diagnostics for ESP32-C5.
//
// NOT part of the validated v6.7 bridge build. Compiled only when
// NH_ZIGBEE_EXPERIMENTAL is defined. Untested on hardware in this session —
// see docs/EXPERIMENTAL-v6.9-ZIGBEE-THREAD.md for scope, rationale and what
// "accepted" requires before this leaves experimental/.
//
// Scope: read-only STATUS and a passive channel SCAN. No network join, no
// pairing, no endpoint emulation, no Thread role. Matches the project's
// "protect the control plane first" principle: this file cannot affect the
// existing v6.7 bridge lock, transport, or command set — it only exists when
// explicitly compiled in, and even then it only ever reports state.
//
// API note: calls below are written against the stable shape documented by
// Espressif's ESP-Zigbee-SDK v2.x (esp-zigbee-lib) for the esp32c5 target.
// If building through the Arduino `Zigbee.h` wrapper instead of raw ESP-IDF,
// verify each `esp_zb_*` call against the wrapper version actually installed
// (arduino-esp32's Zigbee examples directory is the source of truth) before
// relying on exact signatures here — that wrapper's C5 coverage was still
// maturing as of this writing and method names can differ by release.

#ifdef NH_ZIGBEE_EXPERIMENTAL

#include <cstdio>
#include <cstring>
#include <cstdint>

extern "C" {
#include "esp_zigbee_core.h"   // from esp-zigbee-lib (ESP Registry component)
#include "esp_zb_common.h"
}

namespace NH {
namespace ZigbeeExperimental {

enum class StackState : uint8_t { NotInitialized, Initializing, Ready, Fault };

struct Status {
    StackState state = StackState::NotInitialized;
    bool coordinatorRole = false;
    uint8_t channel = 0;        // 11-26 once initialized; 0 = unset
    char note[64]{};
};

inline Status& status() {
    static Status s;
    return s;
}

// One-time, idempotent init of the 802.15.4 radio in coordinator role.
// Does NOT start network formation or join — initialization only.
// Returns false and sets a note on any failure; never half-initializes.
inline bool begin() {
    Status& s = status();
    if (s.state == StackState::Ready) return true;
    s.state = StackState::Initializing;

    esp_zb_platform_config_t platformConfig = {};
    // ESP_ZB_DEFAULT_RADIO_CONFIG / ESP_ZB_DEFAULT_HOST_CONFIG are the
    // documented macros for "radio + host on the same chip" (our case:
    // C5's own 802.15.4 radio, no external RCP). Verify macro names against
    // the exact esp-zigbee-lib version pinned by this project's
    // idf_component.yml before building.
    esp_err_t err = esp_zb_platform_config(&platformConfig);
    if (err != ESP_OK) {
        s.state = StackState::Fault;
        snprintf(s.note, sizeof s.note, "platform_config failed: %d", int(err));
        return false;
    }

    esp_zb_cfg_t zbConfig = {};
    zbConfig.esp_zb_role = ESP_ZB_DEVICE_TYPE_COORDINATOR;
    zbConfig.install_code_policy = false;
    esp_zb_init(&zbConfig);

    s.coordinatorRole = true;
    s.state = StackState::Ready;
    snprintf(s.note, sizeof s.note, "initialized, no join attempted");
    return true;
}

// Fills `out` with a framed-diagnostic-style text block for "ZB STATUS".
// Caller owns formatting of the @C5 BEGIN/END wrapper (see PROTOCOL.md);
// this only produces the body lines.
inline void writeStatusText(char* out, size_t outLen) {
    const Status& s = status();
    const char* stateName =
        s.state == StackState::Ready ? "READY" :
        s.state == StackState::Initializing ? "INITIALIZING" :
        s.state == StackState::Fault ? "FAULT" : "NOT_INITIALIZED";
    snprintf(out, outLen,
        "ZB_STATE=%s\nZB_ROLE=%s\nZB_CHANNEL=%u\nZB_NOTE=%s\n"
        "ZB_JOINED=NO\nZB_EXPERIMENTAL=1\n",
        stateName, s.coordinatorRole ? "COORDINATOR" : "NONE",
        unsigned(s.channel), s.note[0] ? s.note : "n/a");
}

// Passive 802.15.4 beacon scan across channels 11-26. Read-only: reports
// observed PAN IDs and channels, attempts no association. Bounded duration
// (channelDurationMs per channel) so this remains a one-shot diagnostic,
// consistent with the existing 45-second response deadline in PROTOCOL.md.
struct ScanResult {
    uint8_t channel;
    uint16_t panId;
    int8_t rssi;
};

// `results`/`maxResults` are caller-owned; function returns count found.
// NOTE: esp_zb_scan_start / the active-scan callback shape should be
// confirmed against the pinned esp-zigbee-lib version's own scan example
// (e.g. HA_on_off_switch's zdo_default_topology scan path) before this is
// built for real — written here as a structural placeholder with the
// correct intent (passive, bounded, read-only) rather than a guaranteed
// exact call sequence.
inline unsigned passiveScan(ScanResult* results, unsigned maxResults,
                             uint32_t channelDurationMs = 150) {
    (void)channelDurationMs;
    if (status().state != StackState::Ready) return 0;
    // esp_zb_scan_start(...) with ESP_ZB_SCAN_TYPE_ACTIVE or ...PASSIVE,
    // channel mask covering 11-26, then drain results via the registered
    // ZDO scan-complete callback into `results`. Left as a documented stub:
    // see the rationale note at the top of this file for why no specific
    // callback wiring is asserted here without a build to verify it against.
    (void)results; (void)maxResults;
    return 0;
}

} // namespace ZigbeeExperimental
} // namespace NH

#endif // NH_ZIGBEE_EXPERIMENTAL
