# proto-plain: prototype

The plain two-dot screens over the real log. Every write goes through the core
sequencer (`../core/babb.c`, D-32) to the flash journal; screen state is a fold of
the marks.

A told time is written as two entries: a reported statement, then an enacted one
that cites it. Every stretch has its own key. The list is headed by two dots:
finished, or open.

Menu: hold both on the dots. NEXT turns TODAY, LIST, LOG, LOCK, BACK; A takes it.
In the list, the filter at the top is the first row: open it to step all, done, open.
Holding one button steps back; holding both goes to the dots. The menu only reads.

First start: `START`, pick a name (B next, hold B next row, A pick, hold A delete,
both or the tick when done), then hold both to sign. Each shape appears once its
mark is written. No PIN yet.

Signing plays 16 frames (about 15 s; any press skips the pictures, never the
writing): 1-11 are STREAM unfolding to 128 positions and write nothing; 12-16
follow the entries. A restart plays four of them. Serial `f<n>` shows frame n.

| State | A (left) | B (right) |
|---|---|---|
| OUT | punch in with the kind shown | cycle WORK, TEACH, LEARN (the tab shows which) |
| IN | pause | punch out |
| PAUSED | resume | punch out |

Hold A (0.8 s): say the start was earlier. Hold B: say the end was earlier. Then A takes
the minutes shown, B steps them, a hold or 10 s cancels. Told ends draw as a ring with a core.
Times need the clock: `python3 tool/set_clock.py`. Without it they read `--:--`.

Choices made for the trial, not decided: screen off after 15 s; a press on a dark
screen still records; hold after 60 s quiet while out; both buttons held 1 s opens the hold,
and also engages it; the kind returns to work after punching out.
Two touching dots: left filled once started, right filled when done (shown 2 s).
The pause bars sit in the right dot, the kind wedge in the left.

    cc -Wall -Wextra -Isrc test/test_plain.c src/plain.c -o /tmp/t && /tmp/t
    cc -std=c99 -Wall -Wextra -Isrc -I../core -I../port test/test_logbook.c src/logbook.c \
        src/plain.c src/name.c ../core/babb.c ../port/journal.c -o /tmp/tl && /tmp/tl
    BABB_VENDOR=~/vendor/vendor-lilygo-t-qt pio run -t upload

Serial (115200): `a` `b` `h` press A, B, hold both; `A` `B` hold one; `T<local seconds>` sets the clock; `m` lists marks; `p` dumps the screen.
