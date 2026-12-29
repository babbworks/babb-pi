# Babb PI next iteration — staged locally, not pushed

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
| D-23 lap, Mapping B | `babb_lap` atomic pair; gestures are port layer |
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
- `firmware/` PlatformIO + Arduino wiring, NVS storage (namespace
  babbnext, preview journal untouched), Setup211 pins, rotation 2
- Tests: `make test` 20, `make test-port` port 21 + characterization 6
- Firmware NOT compiled here: no PlatformIO toolchain, vendor pinning
  undecided (#1). Flash-and-look remains Morgen's.

## Not yet
Grid UI, crash-injection/flood probes, record format (owner-deferred),
capacity/drift measurement, session/day selection UI.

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
- Remaining: device flash-partition backend for journal (NVS blob or
  raw partition), code list sync, firmware compile/flash on tpad.
