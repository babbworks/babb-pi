# proto-plain: prototype

The plain two-dot screens over the real log. Every write goes through the core
sequencer (`../core/babb.c`, D-32) to the flash journal; screen state is a fold of
the marks.

A told time is written as two entries: a reported statement, then an enacted one
that cites it. Every stretch has its own key. The list is headed by two dots:
finished, or open.

Menu: hold both on the dots. NEXT turns TODAY, LIST, LOG, LOCK, BACK; A takes it.
In the list, the two dots at the top are the first row: open it to switch finished and open.
Holding one button steps back; holding both goes to the dots. The menu only reads.

Correcting: open a record, `FIX`, take START, END or KIND, step the new value, then
WAS and NOW are shown; only `SAVE` writes. Holding one button goes back a step. A
correction is a reported statement and an enacted entry citing it; the latest one
counts and nothing is edited. A time cannot cross a pause, a neighbouring record or
the present. Pauses themselves and removing a record are not covered.

After 2 hours with nothing written on a stretch the screen lights and asks `STILL
IN?`. YES writes a sample that moves no time; NO opens "out, but earlier"; a hold
waves it away for 10 minutes. It never punches out by itself. Serial `S<n>`
shortens the 2 hours until restart; `o<n>` and `q<n>` draw screens without writing.

First start: `START`, pick a name (B next, hold B next row, A pick, hold A delete,
both or the tick when done), then hold both to sign. Each shape appears once its
mark is written. No PIN yet.

Signing plays 16 frames (about 15 s; any press skips the pictures, never the
writing): 1-11 are STREAM unfolding to 128 positions and write nothing; 12-16
follow the entries. A restart plays four of them. Serial `f<n>` shows frame n.

Tap does the act; holding the same button does it qualified (when, how long, what
kind); both buttons step out. `src/map.c` holds the map.

| State | A tap | A hold | B tap | B hold |
|---|---|---|---|---|
| OUT | punch in | in, but earlier | next kind | every kind |
| IN | pause | BREAK, HOW LONG, EARLIER | punch out | out, but earlier |
| PAUSED | resume | BREAK, TO other kinds, HOW LONG | punch out | AT PAUSE, or earlier |

In a list, B moves and A takes; on a value, B steps and A writes; a hold goes back,
and 15 s unused closes it. A hold with nothing to offer says `NOTHING YET`. `TO
TEACH` ends this stretch at the pause and starts the other now. `BREAK` is a claim
on the pause, shown green, counted apart from worked time. A stated length drains
the right ring. Told ends draw as a ring with a core. Times need the clock:
`python3 tool/set_clock.py`. Without it they read `--:--`.

The main screen is a clock: hours in the left circle, minutes in the right, the
fill showing the record (kind by colour, a small dot under the digits for a told
start). The right band fills over each minute; when paused the rest ring takes its
place. `FACE` in the menu holds two lists, `LOOK` and `PULSE`; the choice is kept across
restarts (a device setting, not a log entry). See
`../../docs/proposals/face-options.md`.
The log table is in PSRAM and holds more than the journal partition can (about
14,000 entries); `LOG LOW` appears when about a tenth is left. The record list
shows the newest 256, totals count all. Serial: `M` memory and room, `W<n>` time
reading a made-up log of n entries (writes nothing). `test/test_scale.c` needs
`-std=c11 -DBABB_MAX_MARKS=14500`.

Holding left while working or paused starts with `REST n` and `BREAK n`: the last
length used for each (15 and 30 to start). Take one and the pause, its name and its
length are set together; on a pause under way it counts from the pause's start.

Kinds: WORK, TEACH, LEARN, RELATED, TRAVEL, each declared in the log. While in,
the kind's word sits beside its mark on the top line. For three
seconds after an entry the top line shows its stamp: the gen-spec-2 verb and two
Braille cells, two header bytes (position; phase, estimate, roles, even parity).
`src/stamp.c` derives it, matching `tool/materialize.py`; keep the two in step.
Serial `z<0-5>` previews a stamp and writes nothing.

`SETUP` in the menu opens `SETTINGS`, where interface choices gather. `AFTER OUT`:
`WORK` (default) or `SAME KIND`, kept across restarts. Serial `g30`, `g40` show
its lists and `r<n>` the menu ring, writing nothing.

Serial `Y<half seconds of the day>` poses the working sky face at a chosen time,
for captures; it writes nothing and does not set the clock.

**Hypothetical:** while out, the line under the circles shows a made-up 14:00
shift and the time until it. There is no schedule behind it.

While out, the top line shows the day and month/year at the right (`WED 12/26`).

For testing the screen does not sleep or lock (`SCREEN_STAYS_ON`).

Choices made for the trial, not decided: screen off after 15 s; a press on a dark
screen still records; hold after 60 s quiet while out; both buttons held 1 s opens the hold,
and also engages it; the kind on offer after punching out follows `AFTER OUT`.
Two touching dots: left filled once started, right filled when done (shown 2 s).
The pause bars sit in the right dot, the kind wedge in the left.

    cc -Wall -Wextra -Isrc test/test_plain.c src/plain.c -o /tmp/t && /tmp/t
    cc -std=c99 -Wall -Wextra -Isrc -I../core -I../port test/test_logbook.c src/logbook.c \
        src/plain.c src/name.c ../core/babb.c ../port/journal.c -o /tmp/tl && /tmp/tl
    cc -std=c99 -Wall -Wextra -Isrc -I../core -I../port test/test_fix.c src/fix.c src/records.c \
        src/logbook.c src/plain.c ../core/babb.c ../port/journal.c -o /tmp/tf && /tmp/tf
    cc -std=c99 -Wall -Wextra -Isrc -I../core -I../port test/test_watch.c src/watch.c src/records.c \
        src/logbook.c src/plain.c ../core/babb.c ../port/journal.c -o /tmp/tw && /tmp/tw
    cc -std=c99 -Wall -Wextra -Isrc -I../core -I../port test/test_map.c src/map.c src/watch.c \
        src/records.c src/logbook.c src/plain.c ../core/babb.c ../port/journal.c -o /tmp/tm && /tmp/tm
    BABB_VENDOR=~/vendor/vendor-lilygo-t-qt pio run -t upload

Serial (115200): `a` `b` `h` press A, B, hold both; `A` `B` hold one; `T<local seconds>` sets the clock; `m` lists marks; `p` dumps the screen.
