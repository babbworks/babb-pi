# Which of the 128 can a two-button Babb support?

Proposal, 2026-12-30. Nothing here is adopted. Probe: `verb-candidates-probe.py`.
The verb and symbol studies it draws on are in `babbworks/stream`, under
[design/visual-reference/symbol-layer](https://github.com/babbworks/stream/tree/HEAD/design/visual-reference/symbol-layer),
[the lineage lab](https://github.com/babbworks/stream/tree/HEAD/labs/2026-11-30-primitives-verbs-lineage-muse/artifacts) and
[the v0.1b direction lab](https://github.com/babbworks/stream/tree/HEAD/labs/2026-11-30-v0-1b-direction-claude/artifacts).

## How to read a position

c = 64F + 32S + 16M + 8O + 2R + D. R is in, is, may, to. Three of the bits are
moves on the same act: D undoes it, O puts it on someone else, M makes it pending.
For one self-directed person O stays 0, so a button pair can mean act / undo.

## Candidates

| Babb use | Verb (position) | Relation | Input needed | Judged |
|---|---|---|---|---|
| Punch in / pause (built) | RESUME 32 / SUSPEND 33 | in | none | accepted |
| Told start / pause (built) | ACT 96 / PAUSE 97 | in | time | 97 accepted; 96 written by the device |
| Correct an entry | SUPERSEDE 3 | is | pick entry, new value | accepted, but moves no time by itself |
| Mark now, name later | CAPTURE 64 / DISCARD 65 | in | none | accepted |
| New work code | CREATE 2, DECLARE 18 | is | letter picker | accepted |
| Open a project board | NEST 16 | in | name | accepted |
| Settings | CONFIGURE 34 / UNSET 35 | is | picker | accepted |
| Estimate, aim | ESTIMATE 82, AIM 114 | is | number | accepted |
| Set hours aside | RESERVE 22, EARMARK 86 | to | number | accepted |
| Private note | JOURNAL 66 / STRIKE 67 | is | text (host) | accepted |
| Ask | ASK 84 | may | text (host) | accepted |

Needs a second person (refused 500 when aimed at oneself, accepted when aimed at
another): ATTEST 10, NOTE 74, WITHDRAW 75, RECOMMEND 90, SCHEDULE 88,
ATTEND 104, DEPART 105. So a lone owner's note is JOURNAL, not NOTE.

Order suggested: SUPERSEDE, then CAPTURE/DISCARD, then codes (CREATE, DECLARE).

Limits of the probe: one act on a fresh board each. "Accepted" for a reported
position (64 and up) means record-only: form is checked, nothing is posted.
Pending positions of the punch district (48, 49) were not tried.

## Visual resources

- Nucleus and four quadrants: in contains, is sets, may grants, to moves.
- Transit map: 16 districts of 8; the three moves never leave a district.
  A district is a natural menu.
- Periodic table, hexagram and trigram charts: the same coordinate drawn.
- Muse's verb table (lab 2026-11-30): a scene and rule per position. 122 of 128
  names match the adopted table.
- Two mark sets for in/is/may/to disagree: ∈ ≡ ⊢ → (Reader symbol stamp) and
  circle, crossed disk, triangle, wedge (STREAM in Clay, proposed). Pick one.

## From running the Reader

Draw in: one line per entry; a filter row with counts; refusal as a mark at the
end of the line; details behind a side panel; the same entry in several renderings.
Avoid: long status prose on service tabs, raw ids, small symbol marks.
Seen in the capture, not investigated: the log-note panel printed "Cannot read
properties of undefined (reading 'value')", and Free Form rows read
"None → None · None".
