# Babb PI device stack — staged locally, not pushed

(`next/` staging tree; lands as `device/` at push, see
`docs/07-operational-update.md`.)

Direction: Morgen 2026-12-29 17:16 EST. Repo pushes wait for Morgen
watching. Branch head at staging: `2bc6418`; D-32 staged locally in
`~/workspace/babb-pi-recording-install/docs/decisions.md`.

## Contents
- `docs/01-sequencer-designer-spec.md` — lean designer spec (D-32)
- `docs/02-tray-design.md` — tray design session outcome (D-29)
- `docs/03-build-plan.md` — scope, record-format gating, issue #1 pinning
- `core/babb.h`, `core/babb.c` — portable C99 core, no heap/Arduino
- `tests/test_babb.c` — host tests, `make test`

## Decisions → code
| Decision | Where |
|---|---|
| D-18 class at punch, facet corrects | mark.cls; facet marks cite punch |
| D-19 six primaries | `babb_class` WORK LEARN TEACH RELATED PAUSE REST |
| D-21 excess/unused shown | fold `excess_ms`/`unused_ms` |
| D-22 related counts in work | fold `work_incl_related_ms` |
| D-23/D-35 lap, Mapping B | `babb_lap` composite mark; gestures are port layer |
| D-24 assembly | `babb_assembly` projected, `babb_punch_citing` |
| D-25/D-26 suspension/disposition | suspend/resume; reported disposition |
| D-27 REST/BREAK | `babb_rest(sanctioned, provided_min)` |
| D-28 session/day today framing | `day_boundary_min`, `babb_is_today` |
| D-29 tray | `tray_seq`, `babb_tray_facet/close` |
| D-30 model reported only | model lane + stratum; no enacted path |
| D-31 profile-first claims | header labelling; no wire-format claim |
| D-32 stub + lanes | storage interface stub-first; lane queue in pump |
| #3 totals always replay | fold derives all state from marks |
| #6 occurrence vs commit | `tick_occ` latched, `tick_commit` separate |

## Port (2026-12-29, staged)
- `port/gesture.*` 8 gestures Mapping B, occurrence latched at press edge
- `port/view.*` view model, today framing, date/time, no invented wall time
- `port/app.*` gestures->core, REST/BREAK select, suspension, lock,
  USB anchor/export stub (JSONL)
- `port/storage_file.*` host storage impl, stub-first
- `firmware/` PlatformIO + Arduino wiring, Setup211 pins, rotation 2;
  journal storage is the raw `babbjrn` partition (see below)
- Tests: `make test` 20, `make test-port` port 21 + characterization 6
- Firmware NOT compiled here: no PlatformIO toolchain, vendor pinning
  undecided (#1). Flash-and-look remains Morgen's.

## Not yet
Capacity/drift measurement on device, session/day selection UI.

## D-34 binary journal + grid UI (2026-12-29)
- `port/journal.{h,c}`: binary journal behind core storage interface,
  versioned records, stub-first, CRC32 integrity chain, torn-write
  recovery to last good, capacity accounting, JSONL export.
  Spec: `docs/04-binary-journal-format.md`.
- `port/grid.{h,c}`: character-grid + prefix-search code selection,
  128x128 view model; both-single opens grid, confirm attaches assoc
  via tray facet. Wired into app + firmware draw.
- Tests: `make test-journal-grid` 30 checks (crash-after-stub gap,
  torn tail, corruption stop, capacity refusal, grid nav/confirm/
  cancel/backspace, app tray integration). Core 20, port 21,
  characterization 6 still pass.
- Remaining then: device flash-partition backend, code list sync,
  firmware compile/flash on tpad. Backend since wired (below).

## Crash/flood probes (2026-12-29)
- `tests/test_crash_flood.c`, `make test-probes`: 1,601 cases,
  15,428 checks, 0 failures, 2 distinct findings (lap pair not
  pair-or-neither; model rate limit unimplemented). Evidence and
  capacity table: `docs/05-crash-flood-probes.md`.

## D-35 composite lap/switch + model rate limit (2026-12-29)
- One LAP mark carries end+begin atomically (`instance` ends,
  `instance2` begins, `cls` = successor class, same tick); fold
  handles composite incl. switch class and suspended predecessor.
- Journal format v2: 48 B mark payload (+instance2), 100 B/pair;
  v1 records readable (instance2=0), v2 appends on same chain.
  JSONL gains `inst2`.
- Model rate limit: rolling `model_rate_per_min` (default 6,
  0 = mute) on coordinator clock (`babb_set_now`/`babb_submit_at`),
  loud counted refusals, boundary unaffected.
- Probes rerun: 1,464 cases, 13,059 checks, 0 failures, 0 findings;
  pair-or-neither at every lap write boundary and every
  truncation/corruption offset. Suites: core 20, port 21,
  characterization 6, journal-grid 35.

## Device journal backend (2026-12-29)
- `port/flash_journal.{h,c}`: streaming append-only backend over an
  abstract NOR block device; shared record codec with byte-array
  journal; torn tail sector-skips, corruption stops, full refuses.
- `firmware/partitions.csv`: stock offsets kept (preview NVS
  untouched); former spiffs region is raw `babbjrn` partition.
  `firmware/src/storage_flash.*` binds ESP-IDF partition API.
- Boot: recover -> replay into core -> restore running/held
  (interrupted instance returns held; fold never invents
  cross-boot time). Serial: ANCHOR, EXPORT (streaming JSONL +
  EXPORT-END line), STATUS, FORMAT-JOURNAL CONFIRM.
- Tests: `make test-flash` 34 checks (mock NOR, torn stub/mark,
  sector-skip resume, corruption, garbage/format, capacity,
  absent device, replay/restore/cross-boot fold). `make test-all`
  runs every suite. Design/risks: `docs/06-device-journal-backend.md`.
- Firmware still compiles on tpad, not here.

## Operational update: babb-sync + anchor mark (2026-12-29)
- `tools/babb-sync`: host CLI (stdlib + termios serial, port
  auto-find) — `anchor` / `status` / `export` with chain
  verification by record reconstruction and dated SHA-256
  archive. Tests: `make test-tools` (8, fake serial + golden
  C-journal vector).
- Anchor recorded as journal mark with wall epoch + tz (format
  v3, 108 B/pair; v1/v2 readable); replay restores placement,
  face estimate same-boot only. Export lines gain wall/tz/chain.
- D-36 codes-only principle; rename `next/` -> `device/` at push
  staging. Daily ritual + scope: `docs/07-operational-update.md`.
- Suites: core 20, port 27, characterization 6, journal-grid 46,
  crash-flood 1,576 cases/14,067 checks 0 findings, flash 34,
  tools 8. `make test-all` runs everything.
