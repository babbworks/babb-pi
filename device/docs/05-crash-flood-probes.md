# Crash-injection + flood probes (D-32 proof obligations, 2026-12-29)

Host probe: `tests/test_crash_flood.c`, `make test-probes`.
Result after D-35 composite lap + model rate limit: **1,464 cases,
13,059 checks, 0 failures, 0 findings** (was 1,601/15,428 with 2
findings; scenario shrank 8 marks/768 B to 7 marks/700 B because
lap is one mark). Existing suites: core 20, port 21,
characterization 6, journal-grid 35 (incl. v1-read/v2-append).

Scenario journal: assembly, citing punch, tray facet, composite lap,
end, BREAK rest, end — 7 marks, 700 bytes at 100 B/stub+mark pair.

## Proved

- **Truncation at every byte offset (701):** power death before stub,
  inside stub header/payload/CRC, between stub and mark, inside mark
  header/payload/CRC, and at every pair boundary. Recovered marks are
  exactly the committed prefix; complete stub without mark = exactly
  one typed gap; torn byte count exact; occurrence/commit ticks
  byte-exact after recovery; **recovery fold equals fold of the
  committed prefix** (all totals fields) at every offset.
- **Single-byte corruption at every offset (700):** magic, version,
  type, length, seq, chain, reserved, payload, CRC — recovery stops at
  the corrupted record, prefix intact, later records never trusted.
- **Garbage tails (44):** lengths 1..200 × patterns 00/FF/A5/42 after a
  good journal: marks unchanged, torn tail reported, appends resume
  from last good with correct chain.
- **Death at assembly/citation/facet boundaries (6):** assembly alone
  counts no time; citing punch absent if its pair dies; facet absent
  if its pair dies, punch stands; gap seq identity never reused
  (core now reserves seq before writing the stub).
- **Flood bounds (6 lanes):** designer defaults now enforced in code —
  boundary 8, disposition 8, anchor 4, assembly 16, model 16, sync 4.
  Overflow refuses loudly, counted in `refusals`, log unchanged,
  FIFO within lane.
- **Flood priority:** all lower lanes saturated, boundary submitted
  last writes first — zero lower-lane writes ahead of it; lane order
  disposition > anchor > assembly > model > sync thereafter.
- **Pre-emption:** boundary submitted during a model-lane write is
  written next — latency one intention, never mid-intention; model
  queue resumes FIFO. Pump re-scans lanes after every intention.
- **Capacity refusal:** journal-full punch returns failure with journal
  bytes and marks unchanged; stub-only space leaves typed gap and seq
  advances; core mark capacity accounts queued intentions (no array
  overrun under flood).
- **Occurrence latch:** bounce, double, hold, both-button gestures keep
  first-stable-edge occurrence, commit separate; latch survives
  journal recovery (above).

Fixes made under probe: seq reserved before stub; pump stops on write
failure preserving remaining queue; lane bounds enforced; FIFO queue
order; per-intention lane re-scan; convenience constructors verify
their mark actually landed; lap never queues half a pair;
`bj_replay` preserves the recovery torn-byte report.

## Findings resolved by D-35 (2026-12-29)

1. **Lap pair-or-neither: fixed.** Composite LAP mark (one
   stub+mark write; instance ends, instance2 begins, same tick).
   Death before stub: neither, old instance open. Death after stub:
   typed gap, neither, old instance open. Never end-alone. Proved
   at both write boundaries and at every truncation/corruption
   offset of the scenario journal. Journal format v2 (48 B mark
   payload, instance2); v1 records readable, v2 appends same chain.
2. **Model rate limit: implemented.** Rolling 6/min default
   (`model_rate_per_min`, 0 = mute) on coordinator clock
   (`babb_set_now` / `babb_submit_at` / pump commit), loud counted
   refusals (`rate_refusals`), boundary unaffected during refusal,
   window rolls after 60 s. Proved in probe.

## Capacity numbers (100 B per stub+mark pair, v2)

| Journal size | Marks | Days @20/day | @50/day | @100/day | @200/day |
|---|---:|---:|---:|---:|---:|
| 1 MB (10^6 B) | 10,000 | 500 | 200 | 100 | 50 |
| 1 MiB | 10,485 | 524 | 209 | 104 | 52 |
| 4 MB | 40,000 | 2,000 | 800 | 400 | 200 |
| 4 MiB | 41,943 | 2,097 | 838 | 419 | 209 |

Marks/day counts every stub+mark pair: begins, ends, laps (2),
facets, assemblies, dispositions, anchors; lap/switch is one mark
(D-35). A 50-mark day is roughly
25 punch pairs plus facets/assemblies. Full journal refuses and never
wraps; export/archive flow (issue #5) must trigger well before full.
Flash wear and partition size remain unmeasured on device.
