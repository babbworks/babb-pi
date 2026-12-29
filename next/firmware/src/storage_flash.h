#pragma once
#include "../../port/flash_journal.h"
/* Device binding for the streaming binary journal: dedicated raw
 * data partition "babbjrn" (firmware/partitions.csv), programmed
 * append-only via the ESP-IDF partition API. The preview journal
 * and its NVS namespace are not touched: the partition table keeps
 * the stock nvs/otadata/app offsets and only repurposes the
 * former spiffs region. See docs/06-device-journal-backend.md.
 *
 * storage_flash_open finds the partition and recovers the journal
 * (scan to last good record). Returns 0 on success; -1 if the
 * partition is absent/unreadable, in which case bjf_storage()
 * writes refuse loudly and no punch is silently kept in RAM. */
int storage_flash_open(babb_journal_flash *j);
