# Time: states, actions and records

2026-12-29. **Proposal, drafted by Claude for Morgen. Nothing here is adopted.**
Derived from the fundamentals only: Babb, STREAM and a time service. It takes no
account of current screens, gestures or firmware.

## Three fundamentals

- **Babb** is a personal agent for consequential work, with tasks, notes, time and
  resources. It borrows a model when one is available and keeps serving when none is.
  This table covers time and notes only where the others touch it.
- **STREAM** records who did what, under whose authority. Nothing is edited. A record
  is enacted, reported or projected.
- **A time service** keeps marks at coordinates and answers by a declared fold.
  State is never stored. It is read from the marks.

## Terms

- **Instance:** one piece of time with a start, a kind (work, learn, teach, related)
  and its own key.
- **Running:** the instance whose time is counting. At most one.
- **Paused:** an instance that is still open and not counting. Possibly several.

## Four states

Two separate facts, is something running and is anything paused, give four states.

| Action | Idle | Running | Paused | Running + paused |
|---|---|---|---|---|
| Start | new instance, running | (use switch) | new instance; paused ones stay | (use switch) |
| Pause | none | running one paused | none | running one paused |
| Resume | none | none | chosen one runs | stop the running one, resume the chosen |
| Switch | none | stop, then start | none | stop, then start |
| Stop running | none | ends | none | ends |
| Stop a paused one | none | none | ends, see below | ends, see below |

"none" means the action is not offered.

**Stopping a paused instance** has to say when it ended. D-26 lists the choices: when
paused, when a new one began, or now; or keep it, or convert it. None is forced.

Switching stops the previous instance; pause is only for work you mean to return to
(D-40). Rest and breaks are pauses (below).

## Rest and break

**A plain rest is a pause** (D-41). Nothing else is started. Its length is derived: from
the pause to the next time you are back in, on that work or another. A pause that was
not rest can be named so afterwards.

**Proposed: a break is the same pause carrying a provided span** and who provides it
(yourself, if self-directed). Time over or unused is derived and shown (D-21), never
recorded. The span running out records nothing. A sanction from someone else is
probably a STREAM `may` record, untested (GS2-032).

## What each action records

| Action | Record | STREAM position |
|---|---|---|
| Start | enacted begin | `RESUME` 32, begin |
| Stop | enacted end | `RESUME` 32, end |
| Pause | enacted moment, instance stays open | `SUSPEND` 33 |
| Resume | enacted moment | `RESUME` 32, instant |
| Switch | stop and start, both or neither | |
| Rest | the pause itself | `SUSPEND` 33 |
| Break | the pause, with provided span and sanction | `SUSPEND` 33 |
| Say it ended earlier | report citing the pause | `PAUSE` 97 |

Babb shows its own words. STREAM's names here are positions, not labels.

## Actions that never change the state

| Action | Record | STREAM position |
|---|---|---|
| Name it (code, task) or note it | enacted | `CREATE` 2 |
| Correct | enacted, citing what it corrects | `SUPERSEDE` 3 |
| Recall unpunched time | report, with stated times | `ACT` 96 |
| Confirm a report | enacted, citing it, with a reason | `RESUME` 32, instant |
| Set the clock | anchor | `SPECIFY` (not in the probe) |

A model's records are reports (D-30). With no model, every action above still works.

## What every mark carries

Identity, kind, enacted or reported, instance key, monotonic tick, boot identity, and
clock standing (anchored or not, from what source). A report also names its source.

## Rules Babb must keep itself

STREAM accepted these, or has no rule for them, so Babb enforces:

1. At most one instance running.
2. No pause or resume without a matching instance.
3. A report is confirmed once, with a reason.
4. Records made by one action are written together or not at all.
5. A total states its method, window and day boundary, and whether it includes
   reports and unanchored time.

## Open rules

1. D-19 lists PAUSE and REST as classes. Here rest is what a pause measures. Should
   D-19 be amended?
2. Can you rest when nothing is running, and does it need recording?
3. Do totals include recalled time before you confirm it?

## Evidence

The record forms (except the anchor) ran in `worked-day-stream-probe.py` against the
gen-spec-2 reference pack kernel at STREAM `main` e3bdc6e, with one owner holding an
open grant and one fixed place for every instance. That shows they are accepted, not
that they conform.
