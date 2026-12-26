#ifndef MHS_STORAGE_H
#define MHS_STORAGE_H

#include "mhs/types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    bool   (*read)(uint32_t slot, uint32_t offset, void *dst, size_t len);
    bool   (*erase_slot)(uint32_t slot);
    bool   (*write)(uint32_t slot, uint32_t offset, const void *src, size_t len);
    uint32_t slot_count;
} mhs_storage_io_t;

typedef enum {
    MHS_STORE_OK = 0,
    MHS_STORE_ERR_IO,
    MHS_STORE_ERR_CRC,
    MHS_STORE_ERR_FOREIGN, /* Slot belongs to MoonAcid / MoonLoFi / MoonDrum */
    MHS_STORE_ERR_SIZE
} mhs_storage_result_t;

uint32_t mhs_crc32(const void *data, size_t len);

bool                 mhs_storage_load(const mhs_storage_io_t *io, mhs_project_t *out_proj, uint32_t *out_seq_gen);
mhs_storage_result_t mhs_storage_save_ex(const mhs_storage_io_t *io, const mhs_project_t *proj);

/* 7-bit MIDI SysEx project backup & restore */
size_t mhs_sysex_encode(const mhs_project_t *proj, uint8_t *dst, size_t dst_cap);
bool   mhs_sysex_decode(const uint8_t *src, size_t src_len, mhs_project_t *out_proj);

#endif /* MHS_STORAGE_H */
