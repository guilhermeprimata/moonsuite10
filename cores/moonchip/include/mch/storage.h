#ifndef MCH_STORAGE_H
#define MCH_STORAGE_H

#include "mch/types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    bool   (*read)(uint32_t slot, uint32_t offset, void *dst, size_t len);
    bool   (*erase_slot)(uint32_t slot);
    bool   (*write)(uint32_t slot, uint32_t offset, const void *src, size_t len);
    uint32_t slot_count;
} mch_storage_io_t;

typedef enum {
    MCH_STORE_OK = 0,
    MCH_STORE_ERR_IO,
    MCH_STORE_ERR_CRC,
    MCH_STORE_ERR_FOREIGN, /* Slot belongs to MoonAcid / MoonLoFi / MoonDrum */
    MCH_STORE_ERR_SIZE
} mch_storage_result_t;

uint32_t mch_crc32(const void *data, size_t len);

bool                 mch_storage_load(const mch_storage_io_t *io, mch_project_t *out_proj, uint32_t *out_seq_gen);
mch_storage_result_t mch_storage_save_ex(const mch_storage_io_t *io, const mch_project_t *proj);

/* 7-bit MIDI SysEx project backup & restore */
size_t mch_sysex_encode(const mch_project_t *proj, uint8_t *dst, size_t dst_cap);
bool   mch_sysex_decode(const uint8_t *src, size_t src_len, mch_project_t *out_proj);

#endif /* MCH_STORAGE_H */
