# Binary journal format (D-34, 2026-12-29)

Owner decision: binary journal on device, JSONL export. Profile-first,
not standardized STREAM wire format (D-31).

## Record layout (little-endian, append-only)
Header 16 bytes: magic `BJ` (2), version u8 (=1), type u8 (1=stub,
2=mark), payload_len u16, seq u32, prev_chain u32, reserved u16=0.
Payload, then CRC32 (IEEE) u32 over header+payload. The CRC is the
record's chain value; next record's prev_chain must equal it.

Stub payload 12 bytes: occurrence tick u64, boot_id u32. Written
first (D-32); stub without following mark recovers as typed gap.
Mark payload 44 bytes: tick_occ u64, tick_commit u64, boot_id u32,
instance u32, cite u32, cls/phase/stratum/sanctioned u8 each,
provided_min u16, assoc 8 bytes NUL-padded, 2 reserved bytes.
Stub+mark pair = 32 + 64 = 96 bytes; capacity accounting in code
(`bj_free`, `bj_capacity_marks`); full journal refuses, never wraps.

## Recovery
Scan from offset 0 validating magic, version, type, payload length,
prev_chain, CRC. First failure stops recovery: everything after is
torn tail, reported (`torn_bytes`), never trusted. Recovery returns
to last good record; appends resume from there with correct chain.

## Versioning / migration
Version byte per record. Readers refuse unknown versions by stopping
recovery at that record (never guess). A future version migrates by
exporting JSONL from the old journal and replaying into a new-format
journal; in-place rewriting of history is forbidden. Reserved fields
must be zero in v1 and are the first extension point.

## JSONL export
One JSON object per recovered mark, fields seq/occ/commit/boot/inst/
cite/cls/phase/stratum/sanc/prov/assoc. Export is derived; binary
journal is canonical on device.

## Grid UI
Character grid (0-9 A-Z - /) + prefix search over known small codes;
L1 right, R1 down, L2 left, L-hold select char, R-hold backspace,
R2 confirm candidate, both-single cancel, both-hold confirm prefix
as new code. Both-single from normal mode opens grid; confirmation
attaches assoc as tray facet (D-29). View model fits 128x128.
