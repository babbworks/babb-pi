# A worked day, and how it maps to STREAM

2026-12-29. **Proposal, drafted by Claude for Morgen. Nothing here is adopted and no
STREAM conformance is claimed.** The day is invented. Sources: `docs/decisions.md`
(D-19 to D-30), gen-spec-2 reference pack at STREAM `main` e3bdc6e, and runs of
`worked-day-stream-probe.py` against that pack's Python kernel.

## What was already known

The first drafts were written without reading the weld, the register or the
interruption investigation. Already there:

- Positions 32/33 as a candidate for pause (`interruption-boundary-investigation.md`).
- The reported-interval defect: **GS2-009**.
- Synonym sets for begin and end: **GS2-025**.
- Pause encoding, with a probe owed: **GS2-031**, decided in direction by D-25.
- Reported time accepted and labelled: **D-16**.

New here: runs against the reference pack kernel showing enacted position 32 takes
guarded begin/end pairs, the suspend form of pause works with one limit, and the
confirmation rule is not enforced.

## The short version

1. **Your own punch is enacted and needs nobody's confirmation.** (Morgen, 2026-12-29:
   a self-employed or self-directed person "needs nobody elses's confriamtion";
   confirmation "can't be the default".)
2. A punch is STREAM position 32, begin and end. Its STREAM name is `RESUME`; Babb
   would show its own word.
3. Reports are for what you did not punch as it happened: recalled time, an agent's
   record, a sensor. They wait for your confirmation, at punch-out or later.
4. A STREAM act has no time field. Babb must carry ticks, anchors and stated times
   as data.

This replaces the first draft's mapping of punches to `ACT` / `PAUSE`, which are
positions STREAM treats as reported.

## Why position 32

STREAM positions come in pairs that differ in one bit, enacted or reported. `ACT` (96)
is reported; its enacted twin is 32. `PAUSE` (97) twins with 33, `SUSPEND`. The position
fits a punch (enacted, the thing itself, actual, mine, in). The names `RESUME` and
`SUSPEND` do not, and STREAM holds that the position, not the name, carries the meaning.
This is my reading; whether STREAM intends these positions for a person's own work
needs confirming by whoever owns the standard.

## The day

Gestures are D-23 mapping B, an owner-adopted direction whose details are open. This
document did not check them against the firmware. "L" is the left button, "R" the right.
"In" and "out" are the begin and end of position 32.

| Time | What happens | Gesture | Record | What Babb must add | Open point |
|---|---|---|---|---|---|
| 08:02 | Start work | L | in, work | tick, boot, anchor state | Clock may not be set; the punch must still land |
| 08:05 | "This is G-07" | pick code | `CREATE` (2) kind code | which punch it describes | 4 actions for a recent code, 11 the first time (counted on current screens) |
| 09:15 | Phone call | R | `SUSPEND` (33), a moment; work stays open | time paused is taken off by the fold | D-25 |
| 09:30 | Back | L | `RESUME` (32), a moment | which instance | |
| 10:40 | Switch to studying | L L | out work, in learn | one press, two records | D-25, D-26: work left undisposed |
| 11:10 | Back to the job | L | out learn, in work | resume or new instance | Firmware holds one suspended item |
| 12:00 | Sanctioned break, 30 min | R hold, BREAK | out work, in break | stated span, sanction | D-27. Sanction may belong under `may`; untested |
| 12:40 | Back, 10 min over | L | out break, in work | excess shown (D-21) | |
| 14:00 | Forgot: teaching since 13:45 | unsettled | **report**: `ACT` kind teach | effective 13:45, recalled | No gesture or screen yet |
| 15:30 | Morning code was G-11 | unsettled | `SUPERSEDE` citing the `CREATE` | nothing edited | |
| 17:30 | Leave | R | out, work | that I am done | |
| 17:30 | "Yes, I did teach" | confirm | enacted act citing the report | reason | How it is offered |

## What this gets from STREAM, and what it does not

- **One thing at a time is enforced.** A second punch-in while one is open is refused
  (706), and so is a punch-out with nothing open (603).
- **Switching** must write the punch-out before the punch-in. One press, two records,
  and both must survive a power cut or neither.
- **Pause and done differ.** Pause is `SUSPEND` with the interval still open; done
  is the end of the interval.
- **STREAM does not guard the pause itself.** A moment is accepted whether or not
  anything is open.
- **The job must not be the act's place.** STREAM allows one place at a time, so with
  work on one job suspended, starting another job is refused (703). Keep the place
  fixed and name the job with `CREATE` (a code is a fact about your own record; `DECLARE` is a
  "possible" position and `NOTE` a reported one, so neither fits).
- **A suspended instance needs a key** if another is to start while it lives. With
  keys, the one-thing-at-a-time guard no longer applies, and Babb must enforce it.
- **A `RESUME` that cites a report is a confirmation**, not a return from pause.
- **Confirming once** is Babb's job: the kernel accepted the same report confirmed twice.

## Routes tried for intervals

| Route | Form | Result in the reference kernel | Verdict |
|---|---|---|---|
| Enacted twin | position 32 begin and end, enacted | Accepted and guarded | **Proposed** |
| A | `ACT` begin and end, reported | Begin accepted but opens nothing; end refused (603) | Unusable |
| B | `ACT` begin and end, enacted | Accepted; the same position as an instant is refused (500) | Relies on behaviour the spec appears to forbid |

## Other results

| Probe | Result | What it means for Babb |
|---|---|---|
| Two acts with identical content | Second refused (611) | Every punch needs its tick and boot identity |
| Report without a source | Refused (704) | Reports name who says so |
| Undeclared kind | Refused (712) | Classes are declared at setup, not compiled in |
| `LEARN` verb used as an activity | Refused (710) | Learning time is kind *learn* |
| `ATTEND` for my own activity | Refused (500) | `ATTEND` is the other-party position |

## Findings to take back to STREAM

Item 1 is GS2-009, reproduced here. Items 2 to 4 are now GS2-033 to GS2-035. Nothing has
been filed with STREAM.

1. **Reported intervals cannot exist.** The spec requires a live begin for any end
   (§2.2, §6.3), but record-only acts skip the step that opens one (§1.6 clause 7).
   A recalled or agent-recorded span therefore cannot be a reported begin/end pair.
2. **Kernel and spec appear to disagree on route B.** §1.6 clause 5 requires the
   enacted/reported tag to match the position; `begin` and `end` acts were accepted
   with a mismatch.
3. **The confirmation rule is not enforced.** §6.2 says a report crosses only by an
   enacted act with adjust and reason, once. The kernel accepted a second
   confirmation, and one with neither adjust nor reason.
4. **`FREEZE.md`'s status block** gives a different hash and line count from the pack
   spec file, which does match `MANIFEST.sha256`.

## Not covered

Day boundary and session declaration (D-28), projected assembly (D-24), grants for
agents (D-20), books and budgets (D-21), and confirmation of agent records (D-30).
The probe uses one owner holding an open grant, which is far simpler than real use.

## Questions for Morgen, one at a time

1. **Recalled time** (the 14:00 teaching): D-16 accepts it labelled as reported.
   Should totals include it at once, with the label, or only after you confirm? The
   weld has totals fold enacted intervals and keep reported time separable. Either
   answer leaves D-26 as worded: it says such a pronouncement is a report, not that
   it must wait.
2. When you come back, should "resume" be the default and "new" the exception?
