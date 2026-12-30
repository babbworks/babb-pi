# PLAN — babb-app CLI + Desktop App (proposal)

Standing: coding plan, proposal, not adopted. Based on LAB1-CLI.md and LAB2-BROWSER-UI.md in this folder; D-38 tool split (babb-sync = device interaction, babb-app = operator CLI/GUI), D-17 root+child boards, D-30 model reported/projected only, D-33 vendor mirrors pinned, D-36 names optional/codes-first. Principle throughout: one API, three faces (CLI, desktop/browser UI, device sync); PI proposes, log seals; silence never yes; every write echoes a mark; conflicts both stand.

## 1. Scope and non-goals

In scope, first shippable line:
- Operator CLI `babb` (binary name `babb-app`, alias `babb`) for profiles, boards/subboards, deploy, sync, log fold, tray, grants, tasks, notes, learning, export/verify.
- Desktop app = same API rendered locally: localhost web UI served by `babb serve`, optionally wrapped as a desktop shell. No second system, no cloud account, works offline.
- Device sensing/connecting for T-QT Pro first, other device kinds by seam: discovery (USB serial, BLE, WiFi/mDNS), device registry, capability declaration, pairing grants, sync (anchor/export/deploy) through babb-sync.
- PI collection full inventory (identity, memory, tasks, notes, lists, people, places, codes, kinds, grants, preferences, learning, model rules, collections shape, sync state, conflicts, export).
- Learning engine tiers T0–T3 with evidence→pattern→owner-confirm→rule→score→expiry; device carries distilled T0/T1 rules only.

Non-goals for v1: cloud hosting, multi-user accounts, phone apps, BLE radio firmware completion (host side ready behind capability flag; on-air unproved), trust-root cryptography beyond declared gap + manifest hashing/signing seam, STREAM kernel conformance claims (profile/bridge labelled, GS2 register for divergences).

## 2. Stack

Decision shape (proposal, owner may swap): single-language core so CLI, server, and sync share types and tests; boring dependencies; vendor inputs pinned per D-33.

| Layer | Choice | Why / constraint |
|---|---|---|
| Language | Python 3.12+ for v1 (stdlib-first) | babb-sync already Python stdlib/termios; fastest to correct; port seam kept clean for later Rust/C core reuse |
| CLI parsing | `argparse` subcommands, `--json` everywhere | No dependency; scripting/audit canonical |
| Store | Append-only JSONL authority + SQLite disposable index | SQLite never authority (standing rule); index rebuildable from JSONL |
| API | stdlib `http.server` localhost REST/JSON, token file | No framework lock-in v1; same API CLI calls in-process |
| Desktop UI | Static HTML/CSS/JS served by `babb serve --local`; optional Tauri/Electron wrapper later | Browser UI first (LAB2); wrapper is packaging, not architecture |
| Serial/USB | termios stdlib (existing babb-sync), port auto-find by STATUS probe | Proven on T-QT; GPS-port collision handled by probe, never assume tty name |
| BLE | Host adapter interface; `bleak` optional dependency behind flag | Radio firmware not built; host must not pretend NEARBY works |
| WiFi discovery | mDNS/DNS-SD browse (stdlib socket + optional zeroconf) | Capability-gated; no silent network trust |
| Crypto | hashlib SHA-256 manifest/bundle hashes; signing seam (Ed25519 via optional dep) | Trust root gap declared, not faked |
| Tests | pytest or stdlib unittest; host suites reused from device core | Critical behaviours only, targeted suites |
| Packaging | pipx-installable package; single-file zipapp fallback | VM toolchain wipes apt/pipx — reinstall script pattern applies |

Alternatives recorded: Rust workspace (stronger long-term, slower now; revisit when core stabilises), Go single binary (good distribution, weaker fit with existing Python sync). Plan keeps module boundaries so language swap touches adapters, not data model.

## 3. Repository / module layout

Proposed home: `babbworks/babb-pi` under `app/` (operator tool) beside `device/` (firmware/core) and existing `babb-sync`; or new repo if owner prefers — layout identical either way.

```
app/
  pyproject.toml
  src/babb_app/
    __init__.py
    cli.py            # argparse tree, --json, exit codes, mark echo
    api.py            # in-process API = REST handlers share these functions
    server.py         # localhost HTTP, token auth, static UI serving
    store.py          # JSONL append/read, hash chain, SQLite index rebuild
    model.py          # dataclasses: Mark, Board, Profile, Manifest, Grant, Task...
    fold.py           # declared folds: totals, tray, scores, conflicts
    profile.py        # mould: kinds/units/codes/vocab/preferences/model policy
    manifest.py       # build/hash/sign/verify deploy manifest, dry-run diff
    deploy.py         # push via transport, DEPLOYED mark, rollback = prior manifest
    sync.py           # anchor/export/import bundles, checkpoint, typed gaps
    verify.py         # CRC/hash chain, legs sum zero, schema versions
    collections.py    # uniform list|add|show|edit|forget|export per collection
    learning.py       # T0/T1 engines, pattern/rule lifecycle, scoring, distill
    model_tiers.py    # T2/T3 adapters, grant+budget gate, D-30 labelling
    grants.py         # scope/expiry/delegate/revoke, silence-never-yes checks
    devices/
      registry.py     # device records, capabilities, pairing state
      discovery.py    # USB/BLE/WiFi scanners, dedupe, capability probe
      transport.py    # Transport interface: serial | ble | wifi | file-bundle
      serial_tqt.py   # T-QT Pro: STATUS/ANCHOR/EXPORT/FORMAT-JOURNAL protocol
      ble_adapter.py  # optional, capability-flagged
      wifi_adapter.py # optional, capability-flagged
    ui/               # static desktop/browser UI (no build step v1)
      index.html app.js style.css
  tests/
    test_store.py test_fold.py test_manifest.py test_sync.py
    test_collections.py test_learning.py test_devices.py test_cli.py
    fixtures/         # worked-day JSONL, journal exports, manifest goldens
```

Boundaries: `cli.py` and `server.py` contain no business logic; both call `api.py`. Transports know bytes/ports, never PI semantics. Learning reads marks, writes only proposals/rules via api. UI contains no authority: every button = one API call = one mark or one manifest.

## 4. Data model

### 4.1 Marks (authority)
Append-only JSONL per board: `boards/<board>/log.jsonl`. Each line one mark:

```json
{"v":1,"board":"t-qt","seq":52,"id":"sha256:...","prev":"sha256:...",
 "kind":"WORK","stratum":"enacted|reported|planned",
 "entered_at":"2026-12-30T08:49:00-05:00","intended_at":"2026-12-30T08:49:00-05:00",
 "tick_ms":123456,"anchor_ref":51,"code":"G-07","unit":null,"amount":null,
 "legs":[{"side":"in","category":"cash","amount":120},{"side":"out","category":"earned","amount":-120}],
 "cites":[46],"data":{},"actor":"owner|device:t-qt|model:t2","stamp":"..."}
```

Rules: `seq` monotonic per board; `id` = hash of canonical bytes; `prev` chains; correction/classification/resolution are new marks citing old, never edits; intended vs entered time both recorded (intended defaults to entered); money legs sum zero or mark refuses; unknown kind refuses; reported hollow until confirmed; model marks stratum reported/projected only (D-30).

### 4.2 Boards and profiles
- Board: `{name, parent, kind: root|device|concern|place, profile_ref, created_mark}`. Root = person; child per device/concern; subboard = scoped child folding into parent by citation.
- Profile (PI mould + STREAM profile, one manifest two sections): identity/owner name, vocabulary/UI pack, kinds (primaries WORK/LEARN/TEACH/RELATED/PAUSE/REST/TRAVEL + declared), countable units, codes, accounting 7 points/28 pairs enablement, grants template, preferences (colours one-meaning, hold timings, sleep, totals captions), model policy (rate limit, mute, confirm-at-punch-out), learning distilled rules, sync endpoints. STREAM section judged by kernel rules; PI section never widens authority.
- Manifest: `{profile_hash, board_tree, kinds, units, grants, ui_pack_version, rules_hash, created_at, signer}`; hash cited by device DEPLOYED mark; rollback = redeploy prior manifest as new mark.

### 4.3 PI collections
Each collection item = citing mark(s) or signed manifest section; uniform shape `{id, collection, board, created_mark, cites, state, data}`. Collections: identity, memory (facts/preferences/episodic summaries/forget tombstones), tasks, notes, lists, people (codes first, names only if profile allows, D-36), places, codes, kinds, grants, preferences, learning (evidence/pattern/rule/score), model rules, collections shape, sync state, conflicts, export records. Conflict rule default: both stand, owner resolution mark; revocation propagates first; forget = tombstone, rules citing forgotten evidence flagged.

### 4.4 Device registry
`devices.json` (index; authority = pairing/deploy marks in root log):

```json
{"device_id":"t-qt-01","kind":"lilygo-t-qt-pro","board":"t-qt",
 "transports":["usb-serial"],"capabilities":{"display":"128x128","buttons":2,
 "journal":"binary-v3","ble":false,"wifi":false,"psram":"unknown","battery":"gpio4-unmeasured"},
 "pairing":{"state":"paired|seen|revoked","grant_ref":12,"paired_mark":40},
 "last_seen":"...","last_anchor":51,"last_export_hash":"sha256:...","manifest_hash":"sha256:..."}
```

Capabilities are declared by probe + profile, never assumed: board variant/PSRAM, battery, BLE/WiFi presence stay `unknown` until measured. Unknown capability = feature refuses loudly, not silently degraded.

### 4.5 Index
SQLite tables mirror marks/collections/devices for query speed only; `babb index rebuild` regenerates from JSONL; deleting index loses nothing. Schema versioned; migration = replay.

## 5. Device sensing and connecting

### 5.1 Discovery
`babb device scan [--usb|--ble|--wifi|--all] [--json]`
- USB: enumerate serial ports; probe each with STATUS (existing babb-sync method); identify Babb journal vs foreign device (e.g. GPS NMEA stream) by protocol reply, never by port name; report port, firmware/protocol version, journal state, mark count.
- BLE: scan advertisements for Babb service UUID (when radio firmware lands); payload carries code+place+offers only — never name/identity/log (standing NEARBY law); until then scanner reports `ble: unavailable (firmware)` honestly.
- WiFi: mDNS browse `_babb._tcp`; TXT records carry device kind + capability flags only; connection still requires pairing grant.
- Dedupe by device_id across transports; a device seen on two transports is one registry entry with two routes. Scan is read-only: seeing is not pairing, silence never yes.

### 5.2 Pairing grants
`babb device pair t-qt-01 --board t-qt --scope sync,deploy --for 90d`
- Pairing = operator grant mark: scope (sync / deploy / nearby-hello / model-data), expiry, transport allowed. Device confirms on-face where it has a screen (both-hold human confirmation, genesis-style); headless devices use code entry.
- Revoke: `babb device revoke t-qt-01` — future sync/deploy refuse; past marks stand; revocation propagates first in central sync.
- Nearby/hello grants remain separate, short, scoped (code+place), expiring; pairing for sync never implies nearby disclosure.

### 5.3 Sync over transports
Transport interface: `probe() -> capabilities`, `status()`, `anchor(wall,tz)`, `export(since) -> bundle`, `deploy(manifest) -> deployed_mark|refusal`, `close()`.
- T-QT serial implementation wraps existing protocol: STATUS, ANCHOR, EXPORT, FORMAT-JOURNAL CONFIRM (operator-only, typed confirmation). Anchor pairs tick with host wall/source/uncertainty; durations never wall subtraction. Export verifies CRC/hash chain, reconstructs records, dated archive + sha256, typed-gap tail reported exit 2, never assumed.
- Import: bundle marks append to child board log by citation; duplicates by id skipped; gaps typed; conflicts both stand; checkpoint mark cites export hash.
- Deploy: dry-run diff vs device STATUS/manifest hash → sign → push → device stamps DEPLOYED citing hash → verify readback; failure keeps prior mould, refusal loud, no partial deploy.
- BLE/WiFi transports implement same interface when firmware supports them; capability flag gates UI/CLI options so absent radio never appears as working feature.

### 5.4 Registry commands
```
babb device scan --all
babb device list            # registry: kind, board, pairing, last anchor/export
babb device show t-qt-01    # capabilities incl. unknowns, manifest hash
babb device pair|revoke ...
babb device sync t-qt-01    # anchor + export + import + checkpoint
babb device deploy field --to t-qt-01 --dry-run
```

## 6. API

In-process Python API mirrors REST 1:1. Base `http://127.0.0.1:<port>/api/v1`, bearer token from `~/.babb/token` (0600), localhost only by default; LAN bind requires explicit flag + pairing grant.

| Area | Endpoints (REST) | CLI |
|---|---|---|
| Boards/profiles | GET/POST /boards, /profiles; GET /profiles/{n}/manifest | board/profile new/list/show/edit |
| Deploy | POST /deploy {profile,device,dry_run} | deploy [--dry-run] |
| Devices | GET /devices, POST /devices/scan, /devices/{id}/pair|revoke|sync | device scan/list/show/pair/revoke/sync |
| Log | GET /boards/{b}/log?since=&kind=, GET /boards/{b}/fold?window= | log tail/fold |
| Tray | GET /tray, POST /tray/{seq}/classify | tray list/classify |
| Collections | GET/POST /collections/{name}, /{id}, POST /{id}/forget | <collection> list/add/show/edit/forget/export |
| Grants | GET/POST /grants, POST /grants/{id}/revoke | grant/revoke |
| Learning | GET /learn/patterns|rules, POST /learn/{id}/confirm|reject|revoke, POST /learn/distill | learn status/patterns/confirm/... |
| Sync/export | POST /sync/{device}, GET /export?board=&format=, POST /verify | sync/export/verify |
| Server | POST /serve (CLI only) | serve --local |

Conventions: every mutating response returns `{mark_seq, mark_id, stamp}`; errors structured `{code, message, refusal: true}` with loud refusal semantics (no partial writes); `--json` CLI output = API JSON verbatim; pagination by seq cursor; intended/entered times explicit in payloads.

## 7. Desktop / browser UI

Pages mirror CLI objects (LAB2): Boards, Profiles (kinds/units/codes plain words, true-scale 128×128 two-circle preview), Deploy diff (true-scale, rule additions/removals/expiry), Devices (scan results, registry, capabilities incl. unknowns, pairing state, sync status), Log/Today, Tray, Tasks, Notes, Lists, People/Places (codes first), Grants, Learning (patterns queue tier badges, evidence citations, rules scores/expiry, tier+grant panel), Memory (citations, forget tombstones), Sync/Conflicts (both-stand queue, owner resolution), Export (format/scope/redaction, hash verification).
Rules: confirmation distinct from decoration; intended vs entered time shown on money/confirm; model proposals reported style; every button one API call; no UI-only state; offline-first; desktop wrapper later is packaging only.

## 8. Learning engine implementation

- T0 folds (device+central): usual times, tray age, totals drift, count rates — declared methods in `fold.py`.
- T1 heuristics/scripts: versioned rule files over folds; distilled subset compiled into manifest for offline device execution (prefill/remind/order only, never enact/classify silently/grant).
- T2 small local LLM adapter; T3 complex/hosted adapter: both behind grant (board/window/kinds, expiry) + budget + rate limit; tier/cost/provider/data-scope recorded on every proposal; D-30 labelling enforced in model.py (stratum cannot be enacted for model actor — type-level refusal).
- Lifecycle objects: EvidenceSet (cited marks), Pattern (candidate, expires), Rule (versioned, scoped, expiry), Score fold (hit/miss/override). Confirm/reject/revoke are owner marks; rejection recorded; silence never confirms; expired rules stop firing, history stands.
- Central learns across Babbs; device firings/overrides export as scoring marks; override lowers score, can auto-expire pending review.

## 9. Phases and milestones

Each phase: code + tests + docs sweep + recording (registers/decisions same-day) before next. Estimates are sequencing, not promises.

- **P0 Skeleton (foundation):** package layout, model/store/hash-chain, index rebuild, CLI frame with --json, verify command. Milestone: worked-day fixture imports, folds, verifies; chain tamper detected.
- **P1 Boards/profiles/manifest:** board tree, profile mould, manifest build/hash/dry-run diff. Milestone: field profile manifest golden-tested; diff readable at true scale in CLI text.
- **P2 Device sensing/sync (T-QT):** discovery USB probe, registry, pairing grant, serial transport wrapping babb-sync protocol, anchor/export/import/checkpoint, deploy push + DEPLOYED verification. Milestone: plug T-QT → scan finds it (GPS port rejected) → pair → sync real day → totals match device → deploy profile change → device stamps hash.
- **P3 Collections + tray + grants:** uniform collection grammar, tray classify citing pending stamp, grants scoped/expiring/revoke, tasks/notes/lists/people/places/codes. Milestone: quick OUT ? classified later from CLI; grant expiry refuses.
- **P4 Desktop UI:** localhost server + pages for boards/profiles/devices/log/tray/collections/grants/sync/export; true-scale preview. Milestone: full P2/P3 flow done in browser, same marks as CLI.
- **P5 Learning T0/T1:** evidence/pattern/rule/score lifecycle, distill into manifest, device rule firing marks scored centrally. Milestone: one real pattern confirmed, distilled, fired on device, scored.
- **P6 Model tiers T2/T3:** adapters behind grants/budget, patterns queue UI, D-30 enforcement tests. Milestone: tray classification suggested by T2, owner confirms, enacted only by owner mark.
- **P7 BLE/WiFi transports + central reconciliation:** host adapters capability-gated, signed bundles between Babbs, root fold, conflict queue. Milestone: two child boards reconcile centrally, conflict both-stand resolved by owner mark. (Firmware radio is separate device work; host ready first.)
- **P8 Hardening/packaging:** pipx/zipapp, token/permissions audit, backup/restore drill, archive lifecycle (export-and-truncate coordination with device 512-mark ceiling), docs/workbook regeneration.

## 10. Tests

Critical behaviours, targeted suites, run once per phase gate:
- Store: append/chain verify, tamper/corruption refusal, index rebuild equality, replay migration.
- Fold: worked-day totals, legs sum zero, tray pending counted unclassified, unlike units never added, intended vs entered.
- Manifest/deploy: golden hash, dry-run diff correctness, failure keeps prior mould, DEPLOYED hash mismatch refuses.
- Devices: fake serial transport (GPS-like foreign stream rejected, T-QT STATUS accepted), scan dedupe, pairing scope/expiry/revoke refusals, sync gap typed exit, duplicate import idempotent.
- Collections/grants: uniform grammar, forget tombstone, grant silence-never-yes, delegate cannot widen scope.
- Learning: pattern expiry, confirm-only promotion, score fold hit/miss/override, distilled rule scope/expiry, model actor cannot enact (D-30), tier grant required before T2/T3 call.
- API/UI: CLI --json equals API payload; mutating response echoes mark; token required; localhost bind default.
- Fixtures: worked-day JSONL, real T-QT export capture, manifest goldens, foreign-port capture. No synthetic claim of on-air BLE/WiFi or power behaviour.

## 11. Risks and open decisions

- Trust root/identity still gap: manifest signing seam present, root ceremony undecided — declared, not faked. Owner decision needed before multi-device grants mean much.
- Device ceilings: core RAM 512-mark table binding on current firmware; archive/export-and-truncate lifecycle must land with P2/P8 or sync becomes the bottleneck. PSRAM variant unconfirmed — capability stays unknown until measured.
- BLE/WiFi firmware absent: host plan must not ship UI implying NEARBY works; capability flags + honest unavailable states.
- Sleep/power unmeasured: desktop plan assumes device reachable when plugged/awake; wake/pocket behaviour separate device proof.
- Two firmwares (device/firmware vs proto/plain-ui): deploy manifest must name target firmware/UI pack; canonical face decision owner-held.
- STREAM conformance: profile/bridge labelled; divergences to GS2 register same-day, graduation via STREAM repo only.
- Scope creep: PI inventory is large; phases keep routine path (punch/count/money/tray) ahead of deep operator surfaces. Lean first, extras offered.
- Data safety: JSONL authority means backup = copy folder; export redaction profile required before any sharing; names optional/codes-first default.
- Language choice: Python v1 speed vs long-term single-binary; boundaries keep swap possible. Owner may direct Rust/Go instead — plan phases unchanged.

## 12. First coding slice (immediate next step)

P0+P2 thin vertical: store/model/verify + USB scan/pair/sync for T-QT + log fold CLI. Proves sensing→registry→grant→sync→fold on real device before UI breadth. Acceptance: scan distinguishes T-QT from GPS port; paired sync imports a real day; fold totals match device; verify passes; unpaired device sync refuses loudly.
