#ifndef MDB_SPSC_H
#define MDB_SPSC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(MDB_TARGET_FM1)
/* JieLi pi32v2 Clang lacks <stdatomic.h> __sync_val_compare_and_swap_4.
 * Single-core ARM/pi32v2 main-loop <-> audio-ISR SPSC uses volatile + compiler barrier. */
typedef volatile uint32_t mdb_atomic_u32_t;
#define MDB_ATOM_INIT(v)     (v)
#define MDB_ATOM_LOAD(a)     (*(a))
#define MDB_ATOM_STORE(a, v) do { __asm__ volatile("" ::: "memory"); *(a) = (v); __asm__ volatile("" ::: "memory"); } while (0)
#else
#include <stdatomic.h>
typedef _Atomic uint32_t mdb_atomic_u32_t;
#define MDB_ATOM_INIT(v)     (v)
#define MDB_ATOM_LOAD(a)     atomic_load_explicit((a), memory_order_acquire)
#define MDB_ATOM_STORE(a, v) atomic_store_explicit((a), (v), memory_order_release)
#endif

#define MDB_SPSC_CAP 64u /* power of 2 */

typedef struct {
    uint8_t  type;
    uint8_t  a;
    uint8_t  b;
    uint8_t  c;
    int32_t  i32;
    float    f32;
} mdb_msg_t;

typedef struct {
    mdb_msg_t        buf[MDB_SPSC_CAP];
    mdb_atomic_u32_t head;
    mdb_atomic_u32_t tail;
} mdb_spsc_t;

static inline void mdb_spsc_init(mdb_spsc_t *q)
{
    MDB_ATOM_STORE(&q->head, 0u);
    MDB_ATOM_STORE(&q->tail, 0u);
}

static inline bool mdb_spsc_push(mdb_spsc_t *q, const mdb_msg_t *msg)
{
    uint32_t h = MDB_ATOM_LOAD(&q->head);
    uint32_t next = (h + 1u) & (MDB_SPSC_CAP - 1u);
    if (next == MDB_ATOM_LOAD(&q->tail)) {
        return false;
    }
    q->buf[h] = *msg;
    MDB_ATOM_STORE(&q->head, next);
    return true;
}

static inline bool mdb_spsc_pop(mdb_spsc_t *q, mdb_msg_t *out)
{
    uint32_t t = MDB_ATOM_LOAD(&q->tail);
    if (t == MDB_ATOM_LOAD(&q->head)) {
        return false;
    }
    *out = q->buf[t];
    MDB_ATOM_STORE(&q->tail, (t + 1u) & (MDB_SPSC_CAP - 1u));
    return true;
}

#endif /* MDB_SPSC_H */
