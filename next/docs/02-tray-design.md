# Tray design session outcome (D-29 resolved details)

Standing: resolves D-29 details as design proposal under owner decision
"tray until next punch or screen sleep; own design session later"
(2026-12-29). This is that session's output, staged for owner review.

## What the tray is
After a punch, the tray holds that punch open for facet completion:
customer code, job letters, provided span, sanction claim, association.
Each selection writes its own facet assertion citing the punch (assembly/
facet lane), immediately — the tray is a UI state, not a write cache.
Power death mid-selection: punch and completed facets stand; unmade
selections never existed. (Cache-only holding was rejected: a dead
battery must not erase a definite punch.)

## Lifecycle
1. Opens on any boundary punch (begin/end/lap/switch/suspend/resume).
2. Screen shows tray contents as they accumulate; grid selection
   (number/letter grids, confirm) is the search mechanism.
3. Closes on: next boundary punch, screen sleep, explicit both-single
   home, or session end. No timer — event-bounded per D-29.
4. Facets submitted while tray open = tray assertions (in-moment
   knowledge). Facets after close = reflect assertions. Both legitimate;
   precedence: later assertion supersedes for folds (D-18), original
   punch and tray assertions stand in log. The distinction records when
   knowledge arrived.
5. Queued-but-unwritten tray facets at close keep tray precedence
   (submitted in-moment); sequencer lane order must not reclassify them.

## Interactions
- REST/BREAK (D-27): sanction claimed at selection, provided span is a
  tray facet by grid; timer is View, not record (D-23).
- Assembly (D-24): tray is assembly-after; projected assembly is
  assembly-before. Same facet vocabulary both directions.
- Suspended instance + new begin (D-25/D-26): tray opens for the new
  punch; suspended disposition is reflect business, never tray business.
- Model proposals (D-30): model may pre-fill tray suggestions as
  projected facets; human confirm writes them as tray assertions.
- Backdated/planning (D-28 flag): no tray — spans presented whole,
  reported/projected stratum, different UI logic. Not this iteration.

## Edge cases decided here
- Double facet same kind in tray: last wins for fold, both in log.
- Tray facet contradicting punch class: allowed, D-18 precedence.
- Screen sleep during grid: tray closes, partial grid selection
  discarded (never submitted = never existed), punch stands.
- Both-hold session end with tray open: tray facets flush first
  (disposition lane), then session-end mark.
