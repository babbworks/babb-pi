/* Host file storage impl behind core interface, stub-first (D-32).
 * Device impl is NVS in firmware/src/storage_nvs.cpp, same contract.
 * Record format owner-deferred: this framing is provisional. */
#ifndef STORAGE_FILE_H
#define STORAGE_FILE_H
#include "../core/babb.h"
#include <stdio.h>
typedef struct { FILE *f; unsigned stubs, marks; int fail_mark_after_stub; } storage_file;
babb_storage storage_file_open(storage_file *s, const char *path);
void storage_file_close(storage_file *s);
#endif
