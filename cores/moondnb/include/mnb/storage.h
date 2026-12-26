#ifndef MNB_STORAGE_H
#define MNB_STORAGE_H

#include "mnb/types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    bool   (*read)(uint32_t slot, uint32_t offset, void *dst, size_t len);
    bool   (*erase_slot)(uint32_t slot);
    bool   (*write)(uint32_t slot, uint32_t offset, const void *src, size_t len);
    uint32_t slot_count;
} mnb_storage_io_t;

typedef enum {
    MNB_STORE_OK = 0,
    MNB_STORE_ERR_IO,
    MNB_STORE_ERR_CRC,
    MNB_STORE_ERR_FOREIGN, /* Slot belongs to MoonAcid / MoonLoFi / MoonDrum */
    MNB_STORE_ERR_SIZE
} mnb_storage_result_t;

uint32_t mnb_crc32(const void *data, size_t len);

bool                 mnb_storage_load(const mnb_storage_io_t *io, mnb_project_t *out_proj, uint32_t *out_seq_gen);
mnb_storage_result_t mnb_storage_save_ex(const mnb_storage_io_t *io, const mnb_project_t *proj);

/* 7-bit MIDI SysEx project backup & restore */
size_t mnb_sysex_encode(const mnb_project_t *proj, uint8_t *dst, size_t dst_cap);
bool   mnb_sysex_decode(const uint8_t *src, size_t src_len, mnb_project_t *out_proj);

#endif /* MNB_STORAGE_H */
