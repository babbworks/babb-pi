# COMMS-TEST-PLAN — babb-field + browser comms lab (proposal)

Standing: separate rigorous R&D plan, proposal, not adopted. Companion to
PLAN.md / LAB1-CLI.md / LAB2-BROWSER-UI.md in this folder. This plan covers
only communications testing: device↔base and device↔device, over serial,
BLE, and WiFi. It is a research instrument, not the operator product:
`babb-app` remains the operator CLI/GUI (D-38); **`babb-field`** is the
field/R&D CLI named for this work, and the browser app is its bench face.
Nothing here changes device law: log seals acts, silence never yes, grants
scoped and expiring, conflicts both stand, model output reported/projected
only (D-30), names optional/codes-first (D-36), vendor inputs pinned (D-33).

## 1. Why a separate instrument

Comms failures are where Babb's claims get tested hardest: a punch that
silently drops, a grant that outlives its scope, a sync that invents time,
a nearby hello that leaks identity. The operator app must stay boring and
safe; the test rig must be able to lie, drop, delay, corrupt, replay, and
impersonate — deliberately, measurably, and with every run recorded as
evidence. Separating `babb-field` keeps fault injection out of the product
binary and makes R&D results citable without trusting the tool under test.

## 2. Surfaces

### 2.1 CLI: `babb-field`

One binary, scriptable, `--json` everywhere, exit codes meaningful
(0 pass, 1 test failure, 2 rig/environment failure, 3 inconclusive).
Every run writes a run record (see §7) whether it passes or not.

```
babb-field discover [--usb|--ble|--wifi|--all] [--watch]
babb-field probe <device>                 # STATUS/capability, honest unknowns
babb-field pair <device> --scope ... --ttl ...   # grant + on-face confirm
babb-field revoke <device|grant>
babb-field link <device> --transport serial|ble|wifi
babb-field send <device> <command> [--raw HEX] [--repeat N] [--rate HZ]
babb-field sync <device> [--anchor] [--export] [--deploy MANIFEST]
babb-field relay <devA> <devB> [--via base|direct]   # device-device path
babb-field fault <profile> --target <link>           # arm fault injection
babb-field run <suite|test-id> [--seed N] [--repeat N] [--matrix FILE]
babb-field soak <suite> --duration 8h [--duty-cycle ...]
babb-field capture <link> --out FILE.pcap-ng|jsonl   # wire capture
babb-field verify <run-record|export>    # chain/CRC/legs, independent check
babb-field report <run-id> [--html]      # evidence pack
babb-field serve [--port N]              # browser bench (localhost only)
babb-field rig status|selftest           # rig health before blaming device
```

### 2.2 Browser app: the bench

Served by `babb-field serve`, localhost only, token file, no build step
(static HTML/CSS/JS, same discipline as LAB2). One API: every bench button
is one `babb-field` API call; CLI and bench share code paths and run
records, so a result seen in the browser reproduces from the shell.

Pages:
- **Bench**: live links (device, transport, state, RSSI/baud, last mark),
  discover/probe/pair/revoke, send command, raw frame view.
- **Matrix**: test matrix grid (§5), select cells, run, live pass/fail/
  inconclusive, seed and repeat controls.
- **Faults**: arm/disarm fault profiles per link (§6), active-fault banner
  impossible to miss; faults auto-expire, never persist silently.
- **Wire**: streaming frame log per link, hex + decoded, capture export.
- **Runs**: run records, metrics (§8), diff two runs, evidence pack export.
- **Devices**: registry, capabilities incl. honest unknowns, pairing/grants,
  firmware/build identity, board/profile deployed.
- **Soak**: long-run dashboard — uptime, drops, retries, battery, drift.

The bench renders state; it holds no authority. Pairing/grant/deploy
actions from the bench require the same on-face confirmation as CLI.

## 3. Architecture

```
            ┌─────────────┐   ┌──────────────┐
            │ babb-field  │   │ browser bench│
            │    CLI      │   │  (static UI) │
            └──────┬──────┘   └──────┬───────┘
                   └──── one API ────┘
                          │
              ┌───────────┴────────────┐
              │  rig core              │
              │  discovery · registry  │
              │  transports · faults   │
              │  suites · metrics      │
              │  run records (JSONL)   │
              └────┬──────┬──────┬─────┘
                serial    BLE    WiFi
                   │      │      │
              device A  device B  base/root board
```

- Transports behind one interface: `probe/status/anchor/export/deploy/
  send/recv/capture`, each declaring capabilities and honest unavailable
  states. Serial via termios (existing babb-sync protocol: STATUS probe,
  ANCHOR, EXPORT, FORMAT-JOURNAL CONFIRM); BLE host adapter behind flag
  (radio firmware not built — on-air unproved, never faked); WiFi mDNS
  discovery + socket transport, capability-gated.
- Device↔device paths tested two ways: **via base** (relay through rig,
  fully observable) and **direct** (BLE/WiFi peer link, rig observes via
  capture + device-side logs). Direct results labelled with observation
  limits; unobserved is inconclusive, never pass.
- Fault layer sits between rig core and transport, so the same fault
  profile applies to any link and the device cannot tell rig from world.
- Run records are append-only JSONL + content hashes; SQLite index only,
  disposable, never authority.

## 4. Test doctrine

1. **Claim-shaped tests.** Each test names the claim it can falsify
   (e.g. "no punch silently lost under disconnect mid-export"), not just
   the feature it touches.
2. **Independent verification.** Exports verified by a checker that does
   not share code with the sync path (CRC/hash chain, legs sum zero,
   mark count vs device-reported count, fold equality).
3. **Seeded and repeatable.** Randomness seeded, seed in run record;
   flaky = finding, recorded with rate, never retried into green.
4. **Honest states.** Pass / fail / inconclusive / not-run are distinct;
   unavailable transport is inconclusive with reason, never skipped-quiet.
5. **Device truth wins.** Where rig and device disagree, device log is
   evidence and disagreement is the finding.
6. **No silent anything.** Every test asserts the negative space: no mark
   invented, no grant widened, no identity leaked, no time fabricated.

## 5. Test matrix

Axes: path (device↔base, device↔device via base, device↔device direct) ×
transport (serial, BLE, WiFi) × operation. Cells marked ● required,
○ where capability exists, — not applicable. A cell with no capability
reports inconclusive-unavailable, keeping the gap visible.

| Operation | Serial | BLE | WiFi | Notes |
|---|---|---|---|---|
| Discover (present/absent/foreign device) | ● | ● | ● | Foreign GPS-style port rejected by STATUS probe, never by name |
| Probe capabilities | ● | ● | ● | Unknowns declared, not guessed |
| Pair + grant (scope/TTL/on-face confirm) | ● | ● | ● | Silence/timeout = no grant |
| Revoke (immediate, mid-session, expired) | ● | ● | ● | Past marks stand, future refused |
| Anchor (clock placement) | ● | ○ | ○ | Drift measured, wall never subtracted for duration |
| Punch stream (rate, burst, sustained) | ● | ● | ○ | 512-mark ceiling behaviour loud, never silent drop |
| Export (full, incremental, resume) | ● | ● | ● | Typed-gap tail reported, exit nonzero, never assumed |
| Deploy manifest (dry-run, push, verify hash) | ● | ○ | ● | Failure keeps prior mould; DEPLOYED cites hash |
| Nearby hello (code+place+offers only) | — | ● | ○ | No name/identity/log in advertisement, asserted by capture |
| Ask/grant/deny exchange | ○ | ● | ● | Deny and silence both non-yes, distinct marks |
| Share total (not log) | ○ | ● | ● | Capture asserts no log bytes cross |
| Delegate (cannot widen scope) | ○ | ● | ● | Widening attempt refused and recorded |
| Correction citation across devices | ● | ● | ● | Original stands, correction cites |
| Conflict (same board, two writers) | ● | ● | ● | Both stand until owner resolves |
| Reconnect / resume after drop | ● | ● | ● | No duplicate marks, no lost marks, checkpoint exact |
| Identity/privacy audit of wire | ● | ● | ● | Capture scanned for name/identity/log leakage |

Device↔device specific suites: hello→ask→grant→share→revoke full arc;
peer stale/fade timing; two devices same code collision; grant presented
to wrong peer; replayed grant after expiry; clock disagreement between
peers (coordinates incomparable → refuse, never average).

## 6. Fault injection

Profiles composable per link, armed with TTL, banner in bench, recorded
in run record. Faults target the link, never device internals.

- **Loss/delay**: drop %, delay ms + jitter, reorder window, duplicate.
- **Corruption**: bit flips, truncation at every byte offset (export and
  deploy frames), garbage prefix/suffix, baud/framing errors (serial).
- **Disconnect**: yank mid-frame, mid-export, mid-deploy, mid-punch;
  flapping link (connect/disconnect cycles), half-open (peer silent).
- **Impersonation**: foreign device answering probe, wrong-device grant,
  replayed frames/marks, stale manifest, downgraded protocol version.
- **Clock**: anchor jump, drift injection, peer clock disagreement,
  intended-vs-entered time skew.
- **Load**: punch flood, model-tier flood (rate limit loud + counted),
  export while punching, deploy while tray pending.
- **Power-adjacent**: device reset mid-transfer (where rig can trigger),
  base restart mid-sync, rig crash mid-run (run record must survive).

Each fault test asserts recovery shape: typed gap, loud refusal, prior
mould kept, checkpoint resume — whichever the claim names — plus the
negative space of §4.6.

## 7. Run records and evidence

Every run: id, timestamps (rig wall + monotonic), suite/test ids, seed,
matrix cell, device identities (codes, firmware/build, board/profile),
transport + link parameters, fault profile, frames captured (hash +
path), assertions with outcomes, metrics (§8), verdict per test
(pass/fail/inconclusive/not-run + reason), operator, rig version.
Evidence pack = run record + captures + exports + verify output,
hash-sealed, exportable from CLI and bench identically. Findings graduate
to the recording system (OBS/FND registers, GS2 where STREAM-facing)
same-day, per standing protocol; a red run is a finding, not an embarrassment
to rerun away.

## 8. Metrics

Per link/test/run, reported with distributions, not just means:
- Latency: probe, pair, first mark, export throughput (marks/s, bytes/s),
  deploy time, reconnect/resume time. p50/p95/max.
- Reliability: frame loss/retry counts, disconnects per hour, resume
  success rate, duplicate/lost mark counts (target zero, asserted).
- Integrity: CRC/hash failures detected vs injected (detection rate),
  torn-tail recovery point exactness.
- Clock: anchor offset, drift ppm per device/transport, peer disagreement.
- Power-adjacent: battery delta per sync/export/soak hour where readable;
  unknown declared unknown.
- Privacy: bytes by class on wire (hello/grant/share), leakage scan hits
  (target zero, asserted).
- Soak: uptime, mark ceiling approach behaviour, memory/table growth,
  LOG LOW/FULL face timing vs actual remaining capacity.

Thresholds are claims with owners, set per suite before running; a metric
without a threshold is reported as observation, not verdict.

## 9. Suites and phasing

- **P0 Rig core**: discovery/probe/capture/run-record/verify; serial only;
  rig selftest (loopback, known-good device, foreign-port rejection).
- **P1 Device↔base serial**: full matrix serial column + fault profiles;
  regression suite from every historical comms bug (tpad USB drop shape,
  GPS port collision, stack-canary reboot mid-session, 512-mark ceiling).
- **P2 Bench**: browser app over same API; matrix/faults/wire/runs pages.
- **P3 BLE**: host adapter + hello/ask/grant/share suites the day radio
  firmware lands; until then cells report inconclusive-unavailable and
  host-side payload/state-machine tests run against simulator.
- **P4 WiFi + device↔device direct**: mDNS discovery, peer suites,
  capture-based privacy audit, clock disagreement.
- **P5 Soak + field**: 8h/72h soaks, pocket-week comms diary, multi-device
  (≥3) reconciliation under faults, evidence packs as release gate.

Simulator: a software device speaking each transport, fault-capable,
so suites run in CI without hardware; hardware runs labelled as such and
never substituted by simulator greens.

## 10. Risks and open decisions

- BLE/WiFi firmware absence: rig must not let simulator results read as
  on-air proof; labelling enforced in run records.
- Capture completeness on direct peer links: observation limits stated
  per test; some claims may stay inconclusive until device-side logging.
- Trust root gap: pairing/grant tests assert scope/expiry/revoke behaviour,
  not cryptographic identity, until identity lands — declared, not faked.
- Board variant/PSRAM and battery unknowns affect capacity/power metrics;
  probe declares, metrics carry the caveat.
- Owner decisions owed: `babb-field` repo home (babb-pi `field/` vs own
  repo), threshold values per suite, soak cadence, whether bench ships
  beyond localhost (default: no).

## 11. First slice

`babb-field discover/probe/capture/verify/report` + serial matrix P1 core
tests + run records, bench read-only (links/wire/runs). That alone turns
every future flash-and-punch session into citable comms evidence.
