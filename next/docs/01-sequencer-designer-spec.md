# Lean sequencer designer spec (D-32)

Standing: design note, not adopted law beyond D-32 (stub-first + priority
lanes, owner-adopted 2026-12-29). Parameters provisional until measured
(flash capacity/wear, issue #5). Purpose: pin the contract firmware builds
against; designer tool grows mechanism by mechanism.

## Mechanism in one paragraph
One coordinator is the only writer to the log. Every proposer — buttons,
timer offers, USB anchor, model, sync, heartbeat — submits an *intention*.
The coordinator latches occurrence tick at the stable button edge, queues
the intention in a priority lane, and writes marks one atomic batch at a
time, stub-first: a tiny stub (sequence, latched tick, checksum) lands
before the full mark, so power death mid-write recovers as a typed gap,
never a vanished punch.

## Manipulation points (designer surface)
| Parameter | Range | Default | Who may change | Breaks at extreme |
|---|---|---|---|---|
| Lane order | permutation of 6 lanes | boundary > disposition > anchor > assembly/facet > model > sync/heartbeat | profile only | boundary below model = punch delayed behind proposals |
| Lane bounds (queue depth) | 1..64 per lane | boundary 8, disposition 8, anchor 4, assembly 16, model 16, sync 4 | profile | unbounded = memory exhaustion; too small = loud refusals in normal use |
| Model proposal rate limit | 0..60/min | 6/min | owner grant (D-20/D-30) | high = assembly spam; 0 = model mute |
| Stub contents | fixed v1: seq+tick+boot+checksum | — | nobody (format-versioned) | larger stub = wear; smaller = gap unrecoverable |
| Batch atomicity | pair-or-neither, always | on | nobody | off = torn lap/switch, gap/overlap lies |
| Overflow behaviour | refuse loudly to proposer | refuse | nobody | silent drop forbidden in all profiles |
| Boundary pre-emption | queued intentions only, never mid-batch | on | profile | mid-batch pre-emption tears atomic pairs |
| Occurrence latch source | stable edge / commit | stable edge | nobody | commit = gesture latency inside recorded boundary (FND-006) |
| Heartbeat interval | off / 1..60 min | off (pocket v1) | profile | frequent = flash wear, battery |

## Edges to other mechanisms
- Tray (D-29): facet intentions ride assembly/facet lane; next boundary
  punch closes tray regardless of queued facets — facets already queued
  keep tray precedence, facets submitted after are reflect assertions.
- Gestures (D-23): classifier emits intention at commit, latch tick from
  first stable edge; delta commit−occurrence is device evidence.
- Flash/record format (deferred, #10): stub must survive any format
  choice; stub size × punches/day is the wear input to issue #5.
- Grants (D-20/D-30): model lane exists only under grant; batch-confirm
  is a disposition-lane intention citing the proposal batch.
- Assembly (D-24): projected assembly = assembly-lane write; enacted
  punch citing it = boundary lane, never blocked by its own assembly.

## Deliberately not adjustable
Silent drop; mid-batch pre-emption; occurrence=commit; stub omission;
boundary lane below disposition. These are the honesty floor, not knobs.

## Proof obligations before claims
Crash-injection probe (kill power at each write phase, recover typed gap);
flood probe (model lane saturated, boundary latency bounded by one batch);
overflow probe (loud refusal, log unchanged). GS2-030 contract candidate.

Probe results 2026-12-29 after D-35 (`docs/05-crash-flood-probes.md`,
`make test-probes`: 1,464 cases, 13,059 checks, 0 failures,
0 findings): crash/flood/overflow obligations proved. Composite
LAP mark makes batch atomicity pair-or-neither by construction;
model rate limit implemented (rolling window, coordinator clock).
