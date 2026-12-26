#ifndef MDB_STORAGE_H
#define MDB_STORAGE_H

#include "mdb/types.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    bool   (*read)(uint32_t slot, uint32_t offset, void *dst, size_t len);
    bool   (*erase_slot)(uint32_t slot);
    bool   (*write)(uint32_t slot, uint32_t offset, const void *src, size_t len);
    uint32_t slot_count;
} mdb_storage_io_t;

typedef enum {
    MDB_STORE_OK = 0,
    MDB_STORE_ERR_IO,
    MDB_STORE_ERR_CRC,
    MDB_STORE_ERR_FOREIGN, /* Slot belongs to MoonAcid / MoonLoFi / MoonDrum */
    MDB_STORE_ERR_SIZE
} mdb_storage_result_t;

uint32_t mdb_crc32(const void *data, size_t len);

bool                 mdb_storage_load(const mdb_storage_io_t *io, mdb_project_t *out_proj, uint32_t *out_seq_gen);
mdb_storage_result_t mdb_storage_save_ex(const mdb_storage_io_t *io, const mdb_project_t *proj);

/* 7-bit MIDI SysEx project backup & restore */
size_t mdb_sysex_encode(const mdb_project_t *proj, uint8_t *dst, size_t dst_cap);
bool   mdb_sysex_decode(const uint8_t *src, size_t src_len, mdb_project_t *out_proj);

#endif /* MDB_STORAGE_H */
