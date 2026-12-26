#ifndef MAB_STORAGE_H
#define MAB_STORAGE_H

#include "mab/types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    bool   (*read)(uint32_t slot, uint32_t offset, void *dst, size_t len);
    bool   (*erase_slot)(uint32_t slot);
    bool   (*write)(uint32_t slot, uint32_t offset, const void *src, size_t len);
    uint32_t slot_count;
} mab_storage_io_t;

typedef enum {
    MAB_STORE_OK = 0,
    MAB_STORE_ERR_IO,
    MAB_STORE_ERR_CRC,
    MAB_STORE_ERR_FOREIGN, /* Slot belongs to MoonAcid / MoonLoFi / MoonDrum */
    MAB_STORE_ERR_SIZE
} mab_storage_result_t;

uint32_t mab_crc32(const void *data, size_t len);

bool                 mab_storage_load(const mab_storage_io_t *io, mab_project_t *out_proj, uint32_t *out_seq_gen);
mab_storage_result_t mab_storage_save_ex(const mab_storage_io_t *io, const mab_project_t *proj);

/* 7-bit MIDI SysEx project backup & restore */
size_t mab_sysex_encode(const mab_project_t *proj, uint8_t *dst, size_t dst_cap);
bool   mab_sysex_decode(const uint8_t *src, size_t src_len, mab_project_t *out_proj);

#endif /* MAB_STORAGE_H */
