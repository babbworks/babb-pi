/* Streaming binary-journal backend for raw NOR flash (D-34).
 *
 * Why raw partition, not chunked NVS blobs: the journal is
 * append-only and NOR flash is append-friendly (erased = 0xFF,
 * programming only clears bits). Each stub/mark is programmed
 * exactly once, in place, stub first (D-32); nothing is ever
 * rewritten, so there is no read-modify-write window and no
 * per-record key/index to keep consistent. NVS would rewrite
 * blobs and wear-level opaquely, with torn-write semantics we
 * cannot state. Here torn semantics are exact and host-proved
 * (tests/test_flash_journal.c, mock NOR device).
 *
 * The whole partition is never loaded into RAM: recovery scans
 * record-by-record with one record-sized buffer, replay/export stream.
 *
 * Torn tail rule: bytes after the last good record are never
 * trusted and never overwritten (NOR cannot set cleared bits
 * back). Appends resume at the next erase-sector boundary;
 * recovery recognises that sector skip only when a record at a
 * sector boundary validates against the current chain, so a
 * corrupt record mid-journal still stops recovery (later
 * records chain through it and cannot validate).
 *
 * Full partition refuses, never wraps. Erasure happens only on
 * explicit bjf_format() -- never automatically.
 * Spec: docs/06-device-journal-backend.md. */
#ifndef FLASH_JOURNAL_H
#define FLASH_JOURNAL_H

#ifdef __cplusplus
extern "C" {
#endif
#include "journal.h"

/* Block device: byte-addressed raw flash. All return 0 on success.
 * write() programs bytes (NOR semantics: bits only clear);
 * erase() resets a sector-aligned range to 0xFF. */
typedef struct {
    void *ctx;
    int (*read)(void *ctx, size_t off, uint8_t *buf, size_t len);
    int (*write)(void *ctx, size_t off, const uint8_t *buf, size_t len);
    int (*erase)(void *ctx, size_t off, size_t len);
    size_t size;    /* partition size in bytes */
    size_t sector;  /* erase sector size, e.g. 4096 */
} bj_flash_dev;

typedef struct {
    bj_flash_dev dev;
    size_t append_off;   /* next append offset (sector-skipped) */
    uint32_t chain;      /* chain value of last good record */
    unsigned stubs, marks, gaps; /* gaps: stub without its mark */
    size_t torn_bytes;   /* skipped/untrusted bytes seen at recovery */
    uint32_t max_seq;    /* highest seq incl. gap stubs: never reuse */
    int ready;           /* device present and recovered */
} babb_journal_flash;

void bjf_init(babb_journal_flash *j, bj_flash_dev dev);
/* Scan partition, recover to last good record, set append offset.
 * Returns marks recovered, or -1 if device absent/unreadable. */
int bjf_recover(babb_journal_flash *j);
int bjf_write_stub(void *ctx, uint32_t seq, uint64_t tick, uint32_t boot);
int bjf_write_mark(void *ctx, const babb_mark *m);
babb_storage bjf_storage(babb_journal_flash *j); /* core interface */
/* Replay recovered marks through cb in journal order.
 * Returns marks delivered; cb returning nonzero stops early. */
typedef int (*bjf_mark_cb)(void *ctx, const babb_mark *m);
unsigned bjf_replay(babb_journal_flash *j, bjf_mark_cb cb, void *ctx);
/* Stream JSONL export (one line per recovered mark) through writer.
 * Returns bytes written, or -1 if writer/device failed. */
typedef int (*bjf_write_cb)(void *ctx, const char *buf, unsigned len);
int bjf_export_jsonl(babb_journal_flash *j, bjf_write_cb wr, void *ctx);
size_t bjf_free(const babb_journal_flash *j);
/* Whole stub+mark pairs fitting in free space, before sector-skip
 * losses: an upper bound, stated as such. */
unsigned bjf_capacity_marks(const babb_journal_flash *j);
/* Erase the whole journal partition and reset. Explicit owner
 * action only; destroys journal history, touches nothing else. */
int bjf_format(babb_journal_flash *j);
#ifdef __cplusplus
}
#endif
#endif
