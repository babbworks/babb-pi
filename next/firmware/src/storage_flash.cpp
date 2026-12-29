#include "storage_flash.h"
#include <esp_partition.h>
#include <stddef.h>

/* Custom data subtype for the journal partition; must match
 * firmware/partitions.csv. */
#define BABB_JOURNAL_SUBTYPE ((esp_partition_subtype_t)0x99)

static const esp_partition_t *part;

static int fl_read(void *, size_t off, uint8_t *buf, size_t len)
{
    if (!part || off + len > part->size) return -1;
    return esp_partition_read(part, off, buf, len) == ESP_OK ? 0 : -1;
}
static int fl_write(void *, size_t off, const uint8_t *buf, size_t len)
{
    if (!part || off + len > part->size) return -1;
    return esp_partition_write(part, off, buf, len) == ESP_OK ? 0 : -1;
}
static int fl_erase(void *, size_t off, size_t len)
{
    if (!part || off + len > part->size) return -1;
    return esp_partition_erase_range(part, off, len) == ESP_OK ? 0 : -1;
}

int storage_flash_open(babb_journal_flash *j)
{
    bj_flash_dev dev;
    part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA,
                                    BABB_JOURNAL_SUBTYPE, "babbjrn");
    dev.ctx = 0;
    dev.read = fl_read;
    dev.write = fl_write;
    dev.erase = fl_erase;
    dev.size = part ? part->size : 0;
    dev.sector = part ? part->erase_size : 4096;
    bjf_init(j, dev);
    if (!part) return -1;
    return bjf_recover(j) < 0 ? -1 : 0;
}
