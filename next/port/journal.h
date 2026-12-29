/* Binary journal (D-34, format v2 for D-35 composite lap):
 * versioned records, stub-first, CRC32 +
 * integrity chain, torn-write recovery to last good, capacity
 * accounting, JSONL export. Spec: docs/04-binary-journal-format.md.
 * Backend is a byte array (flash partition / file / NVS blob on
 * device); appends only ever extend len. */
#ifndef JOURNAL_H
#define JOURNAL_H
#include "../core/babb.h"
#define BJ_VERSION 2       /* written version; v1 records readable */
#define BJ_VERSION_MIN 1
#define BJ_HDR 16          /* magic2 ver1 type1 len2 seq4 chain4 crc2pad? see spec */
#define BJ_STUB_PAYLOAD 12 /* tick u64 + boot u32 */
#define BJ_MARK_PAYLOAD 48 /* v2: v1 44 + instance2 u32 at [44..47] */
#define BJ_MARK_PAYLOAD_V1 44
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
#endif
