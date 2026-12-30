# Full time logging from STREAM

2026-12-30. **Proposal, drafted by Claude for Morgen. Nothing here is adopted.**
Read against gen-spec-2 (`e3bdc6e`). "Tested" means the reference kernel judged
it: `full-time-logging-probe.py`. That is exploration, not conformance.

Builds on earlier work, which the first draft of this file missed:
[`babb-working-statement.md`](babb-working-statement.md) (owner-affirmed direction),
[`time-lenses-stocktake.md`](time-lenses-stocktake.md) and
[`master-lens-exploration.md`](master-lens-exploration.md). Screens are catalogued in
[`views.md`](views.md).

## The rule for every screen

A screen is one of three things, and never two at once:

| Kind | What it does | STREAM |
|---|---|---|
| **Act** | writes one entry | an act through the sequencer |
| **View** | reads the log, writes nothing | Reader: derived, disposable, labelled (§12) |
| **Device** | screen, power, lock | not in the log |

The menu built on 2026-12-30 mixes them on one ring.

## One mark for a record

The two dots already say phase. Let them also say stratum, and use them everywhere:
home, list, filter, totals.

| Mark | Meaning | Phase and stratum |
|---|---|---|
| ○○ | nothing open | |
| ●○ | open | enacted begin |
| ● ‖ | suspended | enacted suspend |
| ●● | finished | enacted end |
| ringed core | a time you told and confirmed | reported, recorded once |
| dotted ring | planned | projected (not drawn yet) |

The Reader must also label what it cannot place or stand behind (§9, §12). Today
that is `AT LEAST` and `--:--`.

## What time logging needs, and what STREAM gives

| Need | STREAM | Kernel | Device now |
|---|---|---|---|
| Start, pause, resume, stop | begin, suspend, resume, end (§6.3) | tested | yes |
| Overlapping and paused stretches | a key per interval | tested | journal yes, screen no |
| "I started earlier" | reported instant, then the enacted punch cites it, once (`records`) | tested | yes, since step 1 |
| Correct a finished record | a later entry, never an edit (`SUPERSEDE`) | tested: recorded only | no |
| Plan a stretch, a break with a span | projected; doing it is a new enacted act citing it (§6.2) | tested | no |
| Projects | a board each, its own opening; closed, never reopened (§3, §4) | tested | no |
| "Still on it?" | sample: records, changes nothing (§2.2) | tested | no |
| Yearly review | `standing-with-review` horizon (§3.3) | not checked by kernel | stated only |
| Hours as a quantity (budget, invoice) | books (§8) | one posting tested | no |
| Someone else confirms or permits | `may` grants, attest | not tested | host's job |
| Keep it past 512 entries | seal and snapshot (§10, §11.9) | probed earlier | no |

## Findings that change what is built

1. **Told times have a clean form.** A reported *begin* opens nothing, so its
   *end* refuses 603. State each told time as a reported instant and let the
   enacted punch record it. It can be recorded only once (602). This settles the
   question left open in `genesis-log-folds.md`.
2. **A correction is recorded, not applied.** The kernel accepted `SUPERSEDE` but
   changes no time. Our fold must say what it means, and show both.
   `STRIKE`, `NOTE` and `DISPUTE` refused in the shape I tried; not worked out.
3. **Stretches may overlap, and the journal must allow it now.** The working
   statement expects concurrency soon and says "currently running" is a
   convenience of a small screen, not a law. Two boards were open at once in the
   probe. The device's journal already keys every stretch (an earlier draft here said
   otherwise; only the converter dropped it). The screen offers one at a time.
4. **Paused and running together** is in `time-state-table.md` and STREAM allows
   it, but the device offers only resume or out while paused.
5. **Totals must say what they measure.** With overlap, run time, actor time and
   wall coverage differ. `TODAY` today is run time, from midnight. What a day is
   remains an open question (stocktake, question 1); midnight was a choice made
   in code.

## Order of work

1. **Records right** (built 2026-12-30): keys carried through, told times in the
   form above, the list headed by dots. A start moved earlier is confirmed by a
   `SUPERSEDE` citing the statement; the kernel accepts it, and our fold applies it.
2. **Correct and clock:** correcting a record, setting the clock. Both change what
   an existing record means, so they follow step 1.
3. **Look ahead:** plans and breaks with a span.
4. **Places:** projects as boards, with their opening and closure.
5. **Keep:** seals and snapshot, before 512 entries matters.
6. **Later, mostly host:** books, grants, confirmation by others.

## The list header

Show ●● instead of `ALL`, with the list under it holding finished records only.
Open ones sit above it as ●○ or ● ‖. Pressing the header steps ●● and ●○. There is
no "all": a header of ●● over open records would be saying something untrue.
