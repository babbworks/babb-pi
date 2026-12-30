# Starting, keeping and folding the log

2026-12-30. **Proposal, drafted by Claude for Morgen. Nothing adopted.** Sheet:
`captures/ui-levels-2026-12-29/genesis.png`.

## What exists
- Current firmware: an append-only flash journal (D-34) with stub-first writes, a chain
  check value, torn-write recovery, host tests, and a genesis mark written once on an
  empty log. That mark carries no opening terms.
- Each entry costs 100 bytes (32 stub, 68 mark). The `babbjrn` partition is 1,441,792
  bytes: about 14,400 entries, or about four years at an assumed ten a day.
- The core holds at most 512 marks in memory, about seven weeks at that rate. Folding is
  needed well before the flash fills.
- The plain prototype persists nothing.

## What STREAM requires (gen-spec-2)
- GENESIS is self-authorising and happens once; owner and boundary are authenticated
  outside the kernel (§0.1). A second one refused in the reference kernel (706).
- It states, with no defaults (§3.2): owner and boundary; no parent; profile; horizon,
  reason-relation, purpose, pace, suspension mode; a deadline where the horizon needs
  one; books; kinds with units; initial grants. Omission refuses.
- Time enters through anchors, never as wall-clock truth (§9).
- A seal records the canonical digest of its prefix, act count and effect digest, and is
  irreversible (§10). A snapshot is a cache; full replay wins; pruning needs the seal and
  snapshot retained (§11.9).

Probe on the reference pack kernel: genesis, punch in, pause, resume, punch out, seal,
snapshot, restore, two more punches. Restored and full replay gave the same history and
effect digests. A punch act was 215 bytes in canonical form (toy roles).

## Proposal
1. Reuse the journal. Do not write a second one.
2. Genesis gains the opening terms, confirmed once on the device by holding both
   buttons. The computer supplies the text; the device shows it and you sign.
3. D-17 stands: genesis creates the root Babb board and one child board for this device.
4. Each boot needs a fresh clock anchor. Entries made before it keep their order and
   show no time until anchored.
5. Folds are computed. A seal plus saved fold bounds restart and lets old entries leave
   the device.
6. The device's chain protects storage. STREAM digests are computed on the computer by
   replaying through the kernel. The device's own rules must be at least as strict.

## For Morgen to decide
- Who the owner is on the device (initials? a key held by the computer?).
- Horizon. Proposed `standing-with-review`, reviewed yearly. Also reason-relation,
  purpose, pace and suspension mode, which have no screen on the sheet yet.
- When to seal: by hand, each day, or when the record leaves the device.

## Noticed, not filed
§3.3 says `standing-with-review` states its review point, but the earlier probe's genesis
left the deadline open and was accepted. Needs checking before it goes in the register.

## Built and checked, 2026-12-30 (prototype, not adopted)

The device walks the opening as in, is, may, to, records each term as its own entry
through the sequencer, and `tool/materialize.py` (branch `proto/plain-ui`) turns the
entries into STREAM acts. A test log of the opening, four stretches and one pause:
genesis, device board and every punch accepted by the reference kernel, none refused.

The grouping into in, is, may, to is a device walk-through; in STREAM it is one genesis
act plus one board initiation. Term values were proposed by Claude and confirmed by no one
but by signing: owner's own record; kinds work, teach, learn in hours; all acts, no end
date; purpose own time; serves; standing-with-review, one year; pace slow; suspension
holding. The review point is carried as data that the kernel does not check.

Found, not filed:
- Spec §4.2 names `suspend-while-holding`; the reference kernel accepts only `holding`.
- A new `o` per stretch refuses 703 (one place), so every stretch uses one.
- A reported begin is accepted but opens nothing, and a reported end refuses 603 (GS2-009):
  a told time counts only if the owner's confirmation is also written as an enacted act.
