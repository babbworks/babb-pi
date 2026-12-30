# Potential gen-spec-2 adjustments uncovered by Babb work

Date: 2026-12-29. Status: **register of potentials — proposals and
observations, none adopted, none law.** Morgen directed 2026-12-29 that
any and all potential adjustments or edits to gen-spec-2 (the STREAM
standard) that Babb work uncovers be noted. This register is that note,
seeded from the weld (`babb-gen-spec-weld.md` §4), the working
statement, and the audit. Rule: every Babb finding that touches the
standard gets a row here the same day; a row graduates only by owner
decision in the STREAM repo, with vectors; until then Babb implements
in profile/bridge records and labels the divergence.

Classes: **EXT** extension (standard silent, Babb needs it),
**AMB** ambiguity (standard speaks, Babb exposes two readings),
**BRK** potential declared break (Babb may need to diverge),
**GAP** gap found by probe (standard intends, mechanism missing).

| ID | Class | Potential adjustment | Uncovered by | Proposed home |
| --- | --- | --- | --- | --- |
| GS2-001 | EXT | Monotonic evidence fields in act data (uint64 tick, boot identity, time-tier/quality T0–T3) with fold rules for comparable pairs; incomparable = typed gap | Device time rehearsal; weld §4.1 | Babb profile first; STREAM amendment if general |
| GS2-002 | EXT | Anchor record shape: (monotonic, wall, source, uncertainty interval, grant cited); drift calibration evidence | Weld §4.1; §9 anchors legislated, shape not | Profile bridge; candidate §9 amendment |
| GS2-003 | EXT | Sleep/wake sample acts bounding sleep span with RTC quality; coarse sleep widens uncertainty | Pocketable direction | Profile; candidate extension |
| GS2-004 | EXT | Power states (awake/asleep/dead/charging) as port states distinct from lifecycle and clock pause; unobservable death = interrupted + typed gap at next boot | Weld §4.2 | Device profile; no kernel change expected |
| GS2-005 | EXT | Occurrence vs commit as named data fields with fold precedence (press edge vs classifier decision) | Audit FND-006; weld §4.3 | Profile bridge; candidate extension |
| GS2-006 | AMB | Atomic multi-act transition failure semantics (classification switch = end+begin): partial transition visible/recoverable, never silent success | Audit FND-004 | Profile stated semantics; possible §7 clarification |
| GS2-007 | EXT | Capacity bounds, torn-write recovery to last good record, export-archive ritual, pruning only over sealed prefix with seal+snapshot | Audit FND-004/005; weld §4.4 | Profile §13 bounds; §11.9 already points |
| GS2-008 | EXT | Physical possession as root-trust evidence at port, never a kernel grant; confirmation rituals recorded; lost-device revocation path | Weld §4.5 | Babb profile + Genero identity contract |
| GS2-009 | GAP | Reported-interval pairing: record-only begins did not pair with ends in reference kernel (probe); reported time now owner-accepted for Babb, mechanism must close deliberately | First-device probe; Morgen 2026-12-29 | STREAM issue with vectors; Babb bridge until fixed |
| GS2-010 | AMB | Session/day semantics: explicit session acts vs inferred grouping; "today" needs anchor or manual boundary, neither faked | Audit FND-007; weld §4.6 | Profile; Sessions lens method |
| GS2-011 | AMB | Classification relation (RELATED ⊂ work) in kind tree vs View method — probe-decided | Weld decision 2 | Babb profile; kind-declaration interaction |
| GS2-012 | EXT | Heartbeat/liveness sample acts for Board presence claims, freshness fail-closed | E4/E13 essentials | Profile; candidate Reader method |
| GS2-013 | EXT | Authored profile compositions (`.babbrc`/trade packs) with hash identity | Weld §4.6; §11.3 | Profile compositions |
| GS2-014 | AMB | Engine/budget fields as conserved token kinds under §8 vs new kernel fields | Concept P-06 | §8 application, likely no amendment |
| GS2-015 | AMB | Generational root board + successor genealogy for continuity vs no-resurrection | Weld §1.4 conflict | Profile topology; possible §3/§4 clarification |
| GS2-016 | AMB | Many Babbs vs one-writer-per-board: many boards + contact as the reconcile shape | Weld §1.4; decision 1 | Topology decision first |
| GS2-017 | GAP | Spec text lag: case-folding (d-131) and kind declaration (KIND-01/02) adopted but not fully in welded spec text; pack-vs-versions seam | Weld caveat | STREAM housekeeping sweep |
| GS2-018 | EXT | Concurrency measures as named Reader methods (run/actor/wall/peak, allocation rules) with disposition accounting checksum | Morgen 2026-12-29; Bundy lab | Method registry; Bundy lens graduation path |
| GS2-019 | AMB | Borrowed-model principal: named principal class with reported/projected default strata, uses/expiry bounds | Kernel rehearsal; weld decision 6 | Profile grants; possible §5 note |
| GS2-020 | BRK | None declared yet. Any Babb divergence from gen-spec-2 must land here as a named break before it ships, never as silent preference | Weld §1.1 | — |

## Standing rules for this register

- Same-day capture: a Babb finding touching the standard gets a row
  before the work session ends (recording protocol).
- Each row states class, mechanism, where uncovered, proposed home.
  Unknowns marked unknown.
- Graduation path: row → STREAM repo issue (standard lives there) →
  probe/vectors → owner decision card → amendment or declared break.
  Babb profile implementation may proceed in bridge records while a
  row is open, labelled as such.
- Review at each Babb landing sweep; rows closed only by merged
  amendment, declared break, or explicit owner park.

## GS2-021..032 (2026-12-29 probe + investigation)

- GS2-021 AMB class representation kind vs facet at capture.
- GS2-022 EXT provided-span accounting excess/unused.
- GS2-023 EXT lap/switch atomic pair semantics.
- GS2-024 AMB pause/break/waiting vocabulary.
- GS2-025 EXT profile synonym sets for begin/end.
- GS2-026 AMB device-enacted auto-end authority.
- GS2-027 AMB handover/on-call allocation.
- GS2-028 AMB interruption coverage guidance (suspension/phase/pending/gap).
- GS2-029 EXT projected assembly + enacted citation; abandoned assembly disposition.
- GS2-030 EXT coordinator contract: single-writer sequencer, occurrence latch, atomic batch, stub-first crash rule.
- GS2-031 AMB PAUSE encoding SUSPEND/RESUME vs end+begin (D-25 chose suspend).
- GS2-032 AMB BREAK sanction claim at punch (D-27).

## GS2-033..035 (2026-12-29 worked-day probe)

Probe: `docs/proposals/worked-day-stream-probe.py`, run against the reference
pack kernel at STREAM `main` e3bdc6e. Nothing filed with STREAM.

- GS2-033 GAP enacted/reported tag not checked on `begin`/`end`: spec §1.6 clause 5 requires stored F/stratum to match the position in every stratum, but the kernel accepted enacted `begin`/`end` of `ACT` (c96, reported position) while refusing the same as an instant (500). Proposed home: STREAM issue with vectors; Babb punches at c32 and does not rely on it.
- GS2-034 GAP confirmation rule not enforced: spec §6.2 lets a report cross only by an enacted act with adjust + reason, once; the kernel accepted a second confirmation of the same report, and a citation with neither adjust nor reason. Proposed home: STREAM issue with vectors; Babb enforces once-only and reason itself until fixed.
- GS2-035 GAP reference pack freeze record out of date (document, not kernel): the status block in `FREEZE.md` gives 1929 lines, SHA-256 `799f9d67…`; `spec/gen-spec-2.md` is 1949 lines, `6153a85a…`, which `MANIFEST.sha256` matches. Proposed home: STREAM housekeeping sweep, with GS2-017.
