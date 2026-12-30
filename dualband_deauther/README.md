# dualband_deauther

Dual-band Wi-Fi deauthentication tool for the **Seeed XIAO ESP32-C5**, built for authorized security testing on networks you own (e.g., verifying client resilience against deauth attacks). It targets one SSID across **both of its bands simultaneously** (2.4 GHz + 5 GHz), discovers victim clients on the fly, and keeps them off the network with aimed, unicast deauthentication/disassociation traffic.

> **Use only on networks you administer or have explicit permission to test.. Deauthing networks you don't own is illegal in most jurisdictions.

---

## Hardware / build

| Item | Value |
|---|---|
| Board | Seeed XIAO ESP32-C5 (single radio, dual-band) |
| Toolchain | `arduino-cli`, esp32 core `3.3.12` |
| Build | `./compile.sh` in this directory |
| Serial | 115200 baud |
| Reset | Onboard **B (Boot)** button, GPIO **28**, active-low — press to `esp_restart()` |

Set `TARGET_SSID` at the top of `dualband_deauther.ino` before flashing.

---

## How the attack works (the short version)

On WPA2 (non-PMF) networks, **management frames are unauthenticated**. The client only checks that a deauth frame *claims* to come from its AP's MAC — it cannot verify the sender. So the tool:

1. Spoofs the target AP's BSSID as the frame source (`addr2`).
2. Sends **unicast** deauths addressed to the victim's MAC (modern stacks ignore broadcast deauths).
3. Also sends the **reverse direction** — a deauth spoofed as *from the client* — so the **AP** drops the session keys (PTK) too. Either side believing the lie kills the connection.
4. Alternates **deauth (0xC0)** and **disassociation (0xA0)** frames, so the victim keeps restarting its slowest recovery path (disassoc preserves auth state, forcing the full re-auth dance).
5. Alternates **reason codes 1 / 2** between rounds (some stacks back off longer on "previous auth no longer valid").
6. **Rotates the 12-bit sequence number** per frame — receivers silently drop frames whose seq-ctl matches one already seen, so a fixed value means only the first frame ever lands.
7. **Interleaves both bands** faster than a client can reconnect. A full probe → auth → assoc → 4-way-handshake needs ~100–200 ms of clean airtime on one band. Each band is only ever left silent for ~25 ms before it is hammered again, so no handshake can complete. The victim's OS backs off exponentially and writes the network off.

**PMF/MFP (802.11w) kills this attack completely** — WPA3-required, optional on WPA2. Management frames are cryptographically signed and forgeries are dropped silently. The AP scan output flags such networks with `[PMF]`.

---

## Architecture

```
dualband_deauther.ino            src/deauth_mod/deauth.{h,cpp}
┌───────────────────────┐        ┌────────────────────────────────┐
│ PHASE_SCAN            │        │ wifi_scan_init()  radio init   │
│  find all BSSIDs of   │───────►│ scan_networks()   active scan  │
│  TARGET_SSID          │        │                   both bands  │
│         │ targets     │        ├────────────────────────────────┤
│         ▼             │        │ HARVEST (runs during burst)    │
│ PHASE_BURST forever:  │        │  promisc rx callback captures   │
│  drain mailbox  ──────┼───────►│  victim MACs -> 8-slot ring    │
│  send_deauth_hop() ───┼───────►│  (WiFi task writes, loop reads)│
│   per band, in turns  │        ├────────────────────────────────┤
│  status every 2 s     │        │ send_deauth_hop() one band per │
└───────────────────────┘        │  call: retune, settle, fire    │
                                 └────────────────────────────────┘
```

### Two-phase state machine (`.ino`)

1. **PHASE_SCAN** — one active scan of all channels on both bands (80–300 ms dwell/channel). Collects every BSSID whose SSID matches `TARGET_SSID` (typically the 2.4 GHz + 5 GHz faces of one router). If not found, retries every 5 s.
2. **PHASE_BURST** — forever after:
   - `drain_harvested_clients()` pulls any MACs the harvest caught, dedups, prints `Client locked`.
   - Calls `send_deauth_hop()` once per target BSSID per loop pass, alternating bands (ch 1 → ch 60 → ch 1 …). Until a victim is locked, fire is broadcast-only; the moment a MAC is locked, all subsequent rounds aim unicast frames at it.

### Harvest-while-hammering (client discovery, `deauth.cpp`)

Discovery and attack run **concurrently** on the single radio: promiscuous mode stays on while transmitting, and the RX callback classifies frames heard during the normal band dwells. Three capture paths, all leading into a single-writer/single-reader ring (`PEND_SLOTS = 8`, dropped if full — the loop drains it every pass):

| Frame | Capture condition | What it proves |
|---|---|---|
| **Directed probe request** (mgmt subtype 4) | SSID IE matches the target SSID exactly (wildcard `len==0` probes ignored, so neighbors' phones are never picked up) | a kicked client is looking for this exact network |
| **Auth / assoc / reassoc request** (mgmt subtype 11 / 0 / 2) | `addr3` equals any target BSSID | the victim is attempting a handshake right now |
| **Data frame** | `addr1`/`addr2` equals a target BSSID per the ToDS/FromDS direction bits | a live client is talking to this AP |

Key addressing facts the code relies on (this bit us once — `addr3` is **never** the BSSID in infrastructure data frames; it holds the remote internet host):

- client→AP (ToDS=1, FromDS=0): `addr1`=BSSID, `addr2`=client
- AP→client (ToDS=0, FromDS=1): `addr1`=client, `addr2`=BSSID
- Mgmt frames: `addr1`=DA @ `frame+4`, `addr2`=SA @ `frame+10`, `addr3` @ `frame+16`; IE body starts at `frame+24`, SSID IE (id 0) is required first in probe requests.

Multicast MACs (low bit of byte 0 set) and the APs' own MACs are filtered out before the ring. The callback is gated on `harvest_mode` and armed *after* promiscuous mode is enabled so it can never run half-initialized.

The design is **bait-and-listen**: the deauths themselves make the victim shout (probe/auth/assoc), which is how it gets identified — typically within the first rounds. No sniff phases, no attack pauses, no stored state (victim MACs are found on the fly, every boot; phone "private" MACs are stable per-SSID, so a lock stays valid until the victim forgets the network).

### The hammer (`send_deauth_hop`)

One call = one visit to one band:

1. Look up the BSSID's channel, `esp_wifi_set_channel()`, then `delay(5)` — **critical**. The radio takes a few ms to settle after a 2.4↔5 GHz retune; transmitting sooner can silently go out on the wrong band *with a returned ESP_OK*. This constant must not be reduced.
2. Fire `reps` volleys (`.ino` uses 20). Per volley, alternating subtype deauth/disassoc:
   - 1 broadcast frame (fallback; ignored by modern stacks),
   - per victim: 1 unicast AP→client + 1 spoofed client→AP.
3. `delayMicroseconds(200)` between volleys: a 26-byte frame is ~300 µs of airtime at 1 Mbps; 200 µs keeps the TX queue draining without opening a usable gap. If `tx fail` ever climbs, raise this.

Every `esp_wifi_80211_tx` return code is counted (`hop_stats`), so the serial status line shows *real* TX successes — not just loop iterations.

The forged frame (`build_deauth_frame`, 26 bytes): `[subtype][flags][dur×2][DA][SA][BSSID][seq×2][reason×2]` — little-endian reason code, rotating seq starting at `0x0AB0` (offset from 0 to avoid colliding with genuinely-seen low sequence numbers). Raw injection works via `esp_wifi_80211_tx` plus the `ieee80211_raw_frame_sanity_check` bypass at the top of `deauth.cpp` (returns 1 for magic arg `31337`).

---

## Serial output reference

```
[OK] ESP32-C5 serial ready                          boot
--- N APs --- / --- end ---                         scan results ([PMF] = immune target)
[!] Targets found: 2                                both BSSIDs of TARGET_SSID
[!] Broadcast hammer + background harvest engaged   burst phase entered
[!] Client locked: AA:BB:... (round R)              victim MAC harvested, unicast now live
[~] round R | bands N | clients N | tx ok N fail N  status every 2 s
[!] hop err: ...                                    channel set / lookup failure on that band
[BTN] B button pressed -> resetting...              manual reboot
```

Healthy operation: `tx fail` stays 0, `clients` reaches 1 within seconds of the first kick, rounds advance continuously.

---

## Tuning knobs

| Constant | Where | Effect / guidance |
|---|---|---|
| `reps = 20` | `.ino`, PHASE_BURST | frames per band visit. Higher = denser dwell + longer silence on the *other* band. 20 ≈ 25 ms dwell on a 2-band target. |
| `delay(5)` | `send_deauth_hop` | post-retune radio settle. **Never reduce** — the frame goes out on the wrong band or nowhere, silently. |
| `delayMicroseconds(200)` | `send_deauth_hop` | inter-volley pacing. Lower = denser fire, risk of TX-queue overflow (watch `tx fail`). |
| reason `1`/`2` alternation | `.ino` | different client-side reconnect/backoff behavior. |
| `80 / 300` | `scan_networks` | active-scan dwell per channel (ms). Affects boot scan time only. |
| `PEND_SLOTS = 8` | harvest ring | mailbox depth; overflow silently drops (only ever duplicates). |
| `TARGET_SSID` | `.ino` | the network to attack. |

## Module API (`deauth_mod`)

```cpp
esp_err_t wifi_scan_init();                 // NVS + netif + STA mode + start
esp_err_t scan_networks();                  // fills the ScanResult table (both bands)
void       serial_print_scan();             // formatted table, [PMF] flag
size_t     ap_count();
const ScanResult* AP(size_t i);             // {bssid[6], channel, rssi, auth, ssid[33]}

void harvest_start(const char *ssid, const uint8_t *bssids, size_t n_bssids);
//   bssids: flat array, 6 bytes per BSSID (all bands of the target). Arms
//   promiscuous RX; call once before the hammer loop.
bool harvest_pop(uint8_t *out_mac);         // drain one captured victim MAC

esp_err_t send_deauth_hop(const uint8_t *bssid, const uint8_t *client_macs,
                          size_t n_clients, uint16_t reason, int reps);
//   client_macs: flat array, 6 bytes per client; may be null (broadcast-only).
//   One band per call — alternate bands in a tight loop.

void hop_stats(uint32_t &ok, uint32_t &fail);  // cumulative TX results
```

Limits: `MAX_APS = 24` scan results, `MAX_CLIENTS = 26` victims.

---

## Known constraints & failure modes

- **PMF (802.11w / WPA3)**: immune, by design of the protocol. Nothing to tune — the attack is over before it starts. (Attacks on PMF networks target association instead — evil-twin territory, out of scope here.)
- **Single radio**: both bands are time-sliced. The 5 ms retune settle per visit is unavoidable dead time; a second C5, one parked per band, would remove hopping entirely and is the strongest available hardware upgrade.
- **Channel 60 (DFS under US country code)**: `scan_networks` pins the country to `"US"`; a `hop err` on ch 60 would implicate regulatory restrictions on DFS channels.
- **Quiet victims**: a client only reveals its MAC when it transmits. The broadcast phase is the bait; extremely idle/power-saving clients may take a few extra rounds to talk.
- **Victim MAC rotation**: phones use per-SSID randomized MACs, stable until the network is "forgotten" — so locks persist across reconnects, not across victim resets.

## Deliberate design decisions (do not "fix" without checking)

- **No NVS/persistence of victims** — on-the-fly discovery is self-correcting and keeps the firmware minimal; rejected by design.
- **No per-frame serial logging in the hammer** — serial prints take milliseconds each and would wreck the dwell timing; diagnostics ride on `hop_stats`.
- **Broadcast frames kept despite modern stacks ignoring them** — IoT/legacy devices still honor them, and they double as the bait that makes victims probe.

## Possible next steps

- **Dual-board mode**: same sketch behind a `BAND_24G` / `BAND_5G` build flag, one C5 per band — no hopping, no settle, no clean windows at all.
- **Band-preference bias**: harvest currently discards `rx_ctrl.channel`; recording which band a victim attempts could weight dwell toward it (marginal gain, added complexity).
- **Victim table over serial**: a trivial command channel to list/clear locked MACs without rebooting.
