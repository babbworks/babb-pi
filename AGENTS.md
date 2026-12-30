# Notes for agents working on babb-pi

Babb is a personal agent for consequential work. This repository holds its design
and a trial device: a LilyGO T-QT Pro (128×128, two buttons) keeping a time log.

## Read before acting

| Need | Look in |
|---|---|
| What has been decided, and what has not | `docs/decisions.md` |
| STREAM rules this device must keep, and its gaps | `docs/stream-reference.md` |
| The current device: map of holds, screens, serial commands, tests | `device/proto-plain/README.md` |
| Open proposals | `docs/proposals/` |
| Earlier, fuller firmware | `device/firmware/`, `device/docs/` |

## How to work here

- Foundations first; the interface stays radically plain. Derive screens from
  STREAM and Babb logic, and design a whole before building parts of it.
- Words for records come from gen-spec-2. STREAM is work for Babb.
- **Check the spec text before saying what STREAM does.** `design/stream/` in the
  STREAM repository largely describes an earlier build.
- Proposals are labelled until the owner adopts them. Only the owner records a
  decision. Claim no conformance.
- Commit and push only when asked. This repository is public.

## STREAM rules that are easy to break

1. A new kind is declared before use: in the opening, or by `define_kind` on a
   log already open (712 otherwise).
2. Journal entry ids are stored on the device. Append new enum values; never
   insert or renumber them.
3. Corrections append and cite. Nothing is edited.
4. Durations come from click time only; setting the clock rewrites nothing.
5. `src/stamp.c` and `tool/materialize.py` say the same thing twice. Change both.

## Checks

From `device/proto-plain/`, with
`F="-std=c99 -Wall -Wextra -Werror -Isrc -I../core -I../port"` and
`L="src/records.c src/logbook.c src/plain.c ../core/babb.c ../port/journal.c"`:

| Test | Sources to add |
|---|---|
| `test_stamp` | `src/stamp.c src/watch.c $L` |
| `test_map` | `src/map.c src/watch.c $L` |
| `test_watch` | `src/watch.c $L` |
| `test_fix` | `src/fix.c $L` |
| `test_logbook` | `src/name.c $L` |
| `test_menu` | `src/menu.c src/records.c src/logbook.c src/plain.c ../core/babb.c` |
| `test_plain` | `src/plain.c` |
| `test_scale` | `$L` with `-std=c11 -DBABB_MAX_MARKS=14500` |

`cc $F test/<name>.c <sources> -o /tmp/t && /tmp/t`. The older core has `make test`
in `device/`. Build with `pio run`; a failed build must stop you before any script
talks to the device.

Judge the device's log against the reference kernel (writes nothing):

    python3 tool/materialize.py <stream>/design/gen-spec-2-reference-pack/conformance

## The device

Opening its serial port restarts it and adds a clock entry. It is in daily use:
do not punch, erase or reflash without a reason, and check what state it is in
first. Serial `p` returns the screen; `z`, `y`, `o`, `g` preview without writing.
