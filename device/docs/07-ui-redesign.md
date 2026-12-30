# UI redesign — whole face system (design pass)

Standing: proposal for owner review, 2026-12-29. No code changed.
Evidence: OBS-003 — owner flashed next firmware, smoke gestures worked,
"the number letter grid screen is confusing to use, will need to be
rethought." This pass treats that as entry evidence for the whole face
system, not a grid patch.

Constraints (settled, not reopened here):
- Two buttons, 128×128 round-ish face. Gestures already assigned:
  L1 WORK/lap, L2 LEARN, L-hold TEACH, R1 PAUSE/resume, R2 RELATED,
  R-hold REST, both-single home/grid, both-hold session-end/lock
  (D-23). Primaries are not negotiable in this pass.
- Codes only on device, never customer/job/project names (D-36).
- Tray until next punch or screen sleep (D-29); facets write
  immediately citing the punch; tray is UI state, not a write cache.
- Punch-immediately floor (D-24): association must never delay or
  gate a boundary punch. Any screen that can block punching is wrong.
- Occurrence latched at first stable edge; display never invents
  time; unanchored state is shown, not hidden.

## Diagnosis: why the grid confused

The grid asked the operator to do three jobs at once on 128 pixels:
spell a code character by character, track a 2-D cursor with
asymmetric gestures (L1 right, R1 down, L2 left — no "up"), and
monitor a candidate list that changed as a side effect. Each gesture
meant something different inside the grid than outside it (L1 = WORK
everywhere else, "move right" in grid), so muscle memory fought the
screen. Spelling is also the wrong primary act: the operator almost
always wants a code they have used before, recently, in a small set.
Recognition beats recall, and selection beats spelling, on two
buttons.

Design principles drawn from that:
1. One gesture, one meaning, everywhere. Navigation gestures may
   only appear on screens where primaries are inert, and must still
   rhyme: left button = back/less/previous, right = forward/more/
   next, hold = commit/confirm, both = leave. (See gesture grammar.)
2. Candidate-first: present known codes for selection; spelling is
   the rare fallback, never the front door.
3. Glanceability: each face answers one question in under a second,
   largest type for the answer, everything else subordinate.
4. Error recovery is a gesture, not a menu: both-single always
   leaves safely; nothing unconfirmed is ever written; every
   confirmed facet can be superseded by a later assertion (D-18),
   so no screen needs an undo — correction is re-assertion.
5. The punch is never hostage: any boundary gesture from any
   non-home screen first closes that screen (discarding unconfirmed
   selection) and punches. Association is tray business; the tray
   yields.

## Gesture grammar (proposed, consistent across screens)

Outside selection screens, D-23 primaries stand unchanged. Inside a
selection screen (association, rest span, disposition), primaries
are inert and the grammar is:

| Gesture | Meaning in selection |
|---|---|
| R1 | next candidate / increase |
| L1 | previous candidate / decrease |
| R-hold | confirm highlighted |
| L-hold | back one level (or cancel at top level) |
| both-single | leave screen, discard unconfirmed, punch stands |
| both-hold | session-end/lock (unchanged, flushes tray first) |
| L2 / R2 | jump: previous/next group (see association) |

Rationale: right = forward, left = back is spatial and survives
screen changes; hold-to-confirm makes accidental commits hard while
keeping single taps cheap for scrolling; both-single as universal
"leave" already exists in D-23 (home) and extends naturally.
Boundary-punch escape: L1/R1 inside selection scroll, so how does
the operator punch WORK from inside association? They don't need
to — association lives in the tray after a punch, and the next
punch is a primary gesture only after leaving (both-single) or tray
close. One extra both-single before a punch is the cost; it is
predictable, and tray auto-closes on screen sleep. Alternative
considered: double-tap primaries punch through selection — rejected,
it reintroduces meaning-switching.

## Face system

### Home (idle or held only)
Question: "What day is it, am I anchored, is anything held, what
have I done today?"
- Top: date + [TODAY] frame (or "-- no anchor --" / [NOT TODAY],
  visually distinct, never blank).
- Centre, largest: clock time if anchored, else elapsed-since-boot
  labelled as such — never a fake wall time.
- Below: "held ×N" only when N>0 (absence is the quiet state);
  today's work+related and rest totals, minutes, small.
- Bottom edge: last punch class + code if associated ("WORK 07"),
  so a glance confirms the last act landed.
Removes: permanent "idle held x0" noise. Costs: held count hidden
at zero — acceptable, zero is the expected state.

### Counting (instance running)
Question: "What is counting, for how long, associated with what?"
- Centre, largest: elapsed of running instance, mm:ss then h:mm,
  floor not round-up.
- Above: class name (WORK/LEARN/TEACH/RELATED) + code if set,
  "no code" shown as a quiet prompt only while tray open.
- Below: today's total for that class; held count if >0.
- Tray indicator: a dot/edge mark while tray open, gone when closed
  — the operator learns tray lifetime by seeing it.
Multiple running instances: face shows most recent; R2 cycles
running instances for viewing (view only, no state change) —
flagged as new gesture use, needs owner approval; alternative is
count only ("running ×2") with detail deferred to reflect.

### Tray (post-punch facet completion)
Not a separate screen: counting/home face plus a tray strip.
Question: "What can I still attach to that punch?"
- Strip lists facet slots: code, span (REST), sanction (BREAK),
  each shown filled or empty.
- Both-single from tray opens association (below) — this replaces
  both-single opening the spelling grid directly. Both-single again
  closes tray to plain face. (D-23 both-single = home/grid; this
  refines it to home → tray → association layering.)
- Facets confirm individually and write immediately; strip updates
  as evidence accumulates.

### Rest selection
Question: "Regular REST or BREAK, and how long is provided?"
- R-hold (D-23) opens: two large options, REST / BREAK, R1/L1
  toggle, R-hold confirm. Sanction claimed at punch (D-27).
- If BREAK: span selection next — preset spans (5/10/15/20/30/45/
  60) scrolled R1/L1, R-hold confirm; "no span" is a first-class
  entry, not a failure. Timer is View (D-23); expiry offers
  accept-end, decline leaves open, excess accrues (D-21/D-23).
- Punch back early shortens (already decided); face shows remaining
  provided time counting down, then excess counting up, labelled.

### Disposition (suspended instance, reflect)
Question: "What became of the held thing?"
- Entered from home when held >0 (both-single cycles home → held
  list), never forced at punch time (D-26).
- List held instances: class, code, suspended duration, age.
  R1/L1 scroll, R-hold opens the five dispositions (continue,
  ended-at-pause, ended-new-begin, ended-pronouncement, converted)
  as a scroll list, R-hold confirm, L-hold back.
- Retroactive reported citing the pause (D-26) is a disposition
  entry, not a separate flow.

### Association (codes) — the redesign centre

Three candidate-first alternatives:

**A. Recent-first list (recommended).** One scroll list of codes,
ordered: most recently used first, then most frequent, then the
rest alphabetical. R1/L1 scroll one, L2/R2 jump by first character
group, R-hold confirm, L-hold/both-single leave. Top of list is
"— none —" (explicit no-code) and second is last-used code, so the
common case (same customer as last punch) is: open, R-hold, done —
two gestures. New code entry is the last list entry, "new…",
opening alternative C's digit entry. Face shows 5 codes, highlighted
centre, large type; codes only (D-36).

**B. Two-level: group then code.** First character groups (digits,
then letters) scrolled, confirm drills into codes with that prefix.
Fewer scroll steps for large code sets, but two confirms minimum
and a level to get lost in; recency is buried. Better only if code
count grows past ~50.

**C. Digit-wheel spelling (fallback only).** One character position
at a time, R1/L1 cycle character, R-hold accept and advance,
L-hold backspace, both-single cancel, confirm whole code from a
final "done" position. Slower than grid for spelling but legible:
one cursor, one dimension, same grammar as every other screen.
Exists for genuinely new codes; expected rare.

Recommendation: A with C as its "new…" tail. Removes: 2-D cursor,
spelling-as-front-door, gesture meaning-switching, candidate list
as side effect. Costs: scroll length grows with code count
(mitigated by recency ordering and group jumps); code list must be
maintained (sync via babb-sync later; defaults until then); "new
code" is slower than grid spelling for a practiced operator —
accepted, it is the rare path and correctness beats speed there.

Error recovery in association: wrong code confirmed → reopen tray,
confirm correct code; later assertion supersedes (D-18), both stand
in log. No undo UI needed anywhere in the system for the same
reason — state this on the tray strip once ("re-pick to correct")
until learned.

## Consistency checklist (every screen)
- Right forward, left back, hold commits, both-single leaves.
- Largest type = the screen's one answer.
- Unanchored / not-today / held / tray-open always visible when
  true, absent when false. No silent states.
- Nothing writes before R-hold confirm except boundary punches
  themselves (D-24) and facets already confirmed.
- Screen sleep closes tray and any selection, discarding only
  unconfirmed selection; punch and confirmed facets stand.

## Open questions for owner
1. R2 cycling running instances for view — approve, or count-only?
2. Both-single layering home → tray → association — acceptable
   refinement of D-23, or keep both-single strictly home?
3. Recent-first ordering: recency, frequency, or pinned favourites
   first? (Pinned needs a sync story.)
4. Span presets for BREAK: are 5/10/15/20/30/45/60 the right set?
5. Held-count hidden at zero — agree quiet-zero, or always show?

## What this pass does not do
No code changes; grid.c/app.c untouched. Implementation, if
approved, replaces grid state machine with list selection reusing
tray facet path; characterization tests updated to new gesture map.
Genesis/Bonjour/identity faces are out of scope — owed separately,
not designed here.
