/* Binary journal (D-34, v2 D-35 composite lap, v3 anchor wall):
 * versioned records, stub-first, CRC32 +
 * integrity chain, torn-write recovery to last good, capacity
 * accounting, JSONL export. Spec: docs/04-binary-journal-format.md.
 * Backend is a byte array (flash partition / file / NVS blob on
 * device); appends only ever extend len. */
#ifndef JOURNAL_H
#define JOURNAL_H

#ifdef __cplusplus
extern "C" {
#endif
#include "../core/babb.h"
#define BJ_VERSION 3       /* written version; v1/v2 records readable */
#define BJ_VERSION_MIN 1
#define BJ_HDR 16          /* magic2 ver1 type1 len2 seq4 chain4 crc2pad? see spec */
#define BJ_STUB_PAYLOAD 12 /* tick u64 + boot u32 */
#define BJ_MARK_PAYLOAD 56 /* v3: v2 48 + wall_epoch_min u32 [48..51]
                              + tz_offset_min i16 [52..53] + 2 reserved */
#define BJ_MARK_PAYLOAD_V2 48
#define BJ_MARK_PAYLOAD_V1 44
#define BJ_STUB_REC (BJ_HDR+BJ_STUB_PAYLOAD+4)  /* 32 */
#define BJ_MARK_REC (BJ_HDR+BJ_MARK_PAYLOAD+4)  /* 68 */
/* Shared record codec: byte-array journal and streaming flash
 * backend (port/flash_journal.*) must never diverge on format.
 * Encode returns record length, 0 if cap too small. Decode returns
 * 0 only for a complete record whose prev_chain and CRC validate;
 * -1 for torn/corrupt/foreign/unknown-version bytes. mark may be
 * NULL when only type/seq/chain are wanted (stub records). */
size_t bj_encode_stub(uint8_t *buf, size_t cap, uint32_t seq,
                      uint64_t tick, uint32_t boot, uint32_t prev_chain,
                      uint32_t *out_chain);
size_t bj_encode_mark(uint8_t *buf, size_t cap, const babb_mark *m,
                      uint32_t prev_chain, uint32_t *out_chain);
int bj_decode_record(const uint8_t *buf, size_t avail,
                     uint32_t prev_chain, uint8_t *out_type,
                     uint32_t *out_seq, babb_mark *out_mark,
                     size_t *out_len, uint32_t *out_chain);
/* One JSONL line for a mark; bytes written or -1. Shared by the
 * byte-array and streaming-flash exporters. */
int bj_format_mark_jsonl(const babb_mark *m, char *buf, unsigned cap);
/* As above plus the record's integrity-chain value, so a host
 * export can be chain-verified by reconstructing each record. */
int bj_format_mark_jsonl_chain(const babb_mark *m, uint32_t chain,
                               char *buf, unsigned cap);
typedef struct {
    uint8_t *buf; size_t cap; size_t len; /* used bytes */
    uint32_t chain;        /* chain value of last good record */
    unsigned stubs, marks, gaps; /* gaps: stub without mark */
    size_t torn_bytes;     /* bytes after last good record */
} babb_journal;
void bj_init(babb_journal *j, uint8_t *buf, size_t cap);
/* Scan existing bytes: recover to last good, set len/chain/counts.
 * Returns records recovered; torn tail reported, never trusted. */
unsigned bj_recover(babb_journal *j, size_t existing_len);
int bj_write_stub(void *ctx, uint32_t seq, uint64_t tick, uint32_t boot);
int bj_write_mark(void *ctx, const babb_mark *m);
babb_storage bj_storage(babb_journal *j); /* core storage interface */
/* Capacity accounting */
size_t bj_free(const babb_journal *j);
unsigned bj_capacity_marks(const babb_journal *j); /* whole stub+mark pairs fitting */
/* Replay recovered marks into out[]; returns count. Gaps counted in j. */
unsigned bj_replay(babb_journal *j, babb_mark *out, unsigned max);
/* JSONL export of recovered marks; bytes or -1 if cap insufficient. */
int bj_export_jsonl(babb_journal *j, char *buf, unsigned cap);
uint32_t bj_crc32(const uint8_t *p, size_t n);
#ifdef __cplusplus
}
#endif
#endif
