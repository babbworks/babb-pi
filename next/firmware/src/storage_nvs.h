#pragma once
#include "../../core/babb.h"
/* NVS storage impl, stub-first (D-32). Provisional framing until
 * record-format decision (#10): stub key s<seq>, mark key m<seq> in
 * namespace "babbnext" — separate from preview journal, never
 * overwrites it. Capacity unmeasured (#5). */
babb_storage storage_nvs_open(void);
