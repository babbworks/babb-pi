# Device journal backend (D-34 wiring, 2026-12-29)

The binary journal now records on device. This replaces the
provisional NVS key-per-mark storage (`storage_nvs.*`, removed).

## Choice: dedicated raw partition, not chunked NVS

- The journal is append-only; NOR flash is append-friendly
  (erased = 0xFF, programming only clears bits). Each stub and
  mark is programmed exactly once, in place, stub first (D-32).
  Nothing is rewritten, so there is no read-modify-write window
  and no index to keep consistent with the data.
- Chunked NVS blobs would rewrite on every append, wear-level
  opaquely, and give torn-write semantics we cannot state.
  Here torn semantics are exact and host-proved against a mock
  NOR device (`tests/test_flash_journal.c`, `make test-flash`).
- Streaming, never whole-partition RAM: recovery scans
  record-by-record with one 68-byte buffer; replay and JSONL
  export stream through callbacks. Record codec is shared with
  the byte-array journal (`bj_encode_*` / `bj_decode_record`),
  so host and device formats cannot diverge.

## Partition layout (`firmware/partitions.csv`)

Stock Arduino `default.csv` offsets/sizes for nvs, otadata,
app0, app1, coredump — unchanged, so flashing this table does
not move or erase the preview journal's NVS namespace. The one
change: the former spiffs region (0x290000, 0x170000 = 1.4375
MiB) becomes `babbjrn`, data subtype 0x99, raw append-only.
Capacity ≈ 15,000 stub+mark pairs before sector-skip losses;
the binding limit today is the core's 512-mark RAM table
(replay overflow is counted and reported in STATUS, punches
refuse when full — export/archive path still owed).

First flash: that region may hold old filesystem bytes or be
erased. Recovery treats garbage as a torn tail and sector-skips
it; `FORMAT-JOURNAL CONFIRM` over serial erases the journal
partition only, for a clean start. Erasure is never automatic.

## Recovery and torn writes

Scan from offset 0 validating magic, version, type, length,
prev_chain, CRC (format doc 04). Last good record wins; stub
without mark is a typed gap and its seq is never reused
(`max_seq` raises the core's `next_seq` past gaps).

NOR-specific rule: torn bytes are never overwritten (cleared
bits cannot be set back). Appends resume at the next erase-
sector boundary (4 KiB). Recovery recognises a sector skip
only when a record at a sector boundary validates against the
current chain — so corruption mid-journal still stops recovery,
because successors chain through the corrupt record and cannot
validate. A failed/partial program poisons the rest of its
sector in-session the same way. Full partition refuses, never
wraps.

## Boot sequence (`firmware/src/main.cpp`)

1. `storage_flash_open`: find `babbjrn` via ESP-IDF partition
   API, recover. Absent partition → face shows NO JOURNAL and
   storage writes refuse loudly; no punch is kept RAM-only.
2. Replay recovered marks into core (`babb_replay_mark`, no
   storage writes), raise `next_seq` past gap stubs.
3. `app_restore_state`: running/suspended derived from marks.
   An instance left open by a previous boot is interrupted —
   it returns held (suspended), never silently running; resume
   is an explicit punch. Fold accrues a segment only within
   the boot that started it, so dead time is never invented.

## Serial commands (physical possession = authority, for now)

- `ANCHOR <epoch_min> <tz_offset_min>` — recorded as a journal
  mark (wall + tz), replies `ANCHOR-OK seq=...`; placement is
  replay-restored, estimate same-boot only. Driven by
  `tools/babb-sync anchor`.
- `EXPORT` — JSONL streamed from flash, line by line, then a
  final `EXPORT-END bytes=<n>` line (strip it host-side; it is
  not JSON). No RAM ceiling on export size.
- `STATUS` — one `JOURNAL ...` line: marks/stubs/gaps/torn/
  append/free/capacity/core marks/next_seq/replay overflow.
  Also printed at boot.
- `FORMAT-JOURNAL CONFIRM` — erases journal partition only,
  reinitialises core/app. Preview NVS untouched.

## Remaining risks / owed

- Firmware not compiled here (no PlatformIO on this machine);
  Morgen compiles on tpad. Compile-risk spots: `esp_partition.h`
  API names, custom subtype cast, `board_build.partitions`
  option, `Serial.printf`/`write` signatures.
- Verify the preview was flashed with the stock partition
  table before first flash of this table; if it used a custom
  table, nvs offset could differ and preview data would be
  stranded (not erased, but unreachable).
- 512-mark core table is the real capacity ceiling until an
  archive/export-and-truncate story exists; journal partition
  holds far more than core can replay.
- Wear: append-only, one program per record, erase only on
  explicit format — wear is negligible at punch rates; sector
  skips after torn writes waste at most 4 KiB each.
