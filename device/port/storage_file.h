/* Host file storage impl behind core interface, stub-first (D-32).
 * Device impl is the raw-partition flash journal
 * (port/flash_journal.*, firmware/src/storage_flash.cpp).
 * Record format owner-deferred: this framing is provisional. */
#ifndef STORAGE_FILE_H
#define STORAGE_FILE_H

#ifdef __cplusplus
extern "C" {
#endif
#include "../core/babb.h"
#include <stdio.h>
typedef struct { FILE *f; unsigned stubs, marks; int fail_mark_after_stub; } storage_file;
babb_storage storage_file_open(storage_file *s, const char *path);
void storage_file_close(storage_file *s);
#ifdef __cplusplus
}
#endif
#endif
