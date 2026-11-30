#pragma once
typedef struct { int dummy; } esp_partition_t;
const esp_partition_t *esp_ota_get_next_update_partition(const esp_partition_t *);
