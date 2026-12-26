#ifndef MAB_SPSC_H
#define MAB_SPSC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(MAB_TARGET_FM1)
/* JieLi pi32v2 Clang lacks <stdatomic.h> __sync_val_compare_and_swap_4.
 * Single-core ARM/pi32v2 main-loop <-> audio-ISR SPSC uses volatile + compiler barrier. */
typedef volatile uint32_t mab_atomic_u32_t;
#define MAB_ATOM_INIT(v)     (v)
#define MAB_ATOM_LOAD(a)     (*(a))
#define MAB_ATOM_STORE(a, v) do { __asm__ volatile("" ::: "memory"); *(a) = (v); __asm__ volatile("" ::: "memory"); } while (0)
#else
#include <stdatomic.h>
typedef _Atomic uint32_t mab_atomic_u32_t;
#define MAB_ATOM_INIT(v)     (v)
#define MAB_ATOM_LOAD(a)     atomic_load_explicit((a), memory_order_acquire)
#define MAB_ATOM_STORE(a, v) atomic_store_explicit((a), (v), memory_order_release)
#endif

#define MAB_SPSC_CAP 64u /* power of 2 */

typedef struct {
    uint8_t  type;
    uint8_t  a;
    uint8_t  b;
    uint8_t  c;
    int32_t  i32;
    float    f32;
} mab_msg_t;

typedef struct {
    mab_msg_t        buf[MAB_SPSC_CAP];
    mab_atomic_u32_t head;
    mab_atomic_u32_t tail;
} mab_spsc_t;

static inline void mab_spsc_init(mab_spsc_t *q)
{
    MAB_ATOM_STORE(&q->head, 0u);
    MAB_ATOM_STORE(&q->tail, 0u);
}

static inline bool mab_spsc_push(mab_spsc_t *q, const mab_msg_t *msg)
{
    uint32_t h = MAB_ATOM_LOAD(&q->head);
    uint32_t next = (h + 1u) & (MAB_SPSC_CAP - 1u);
    if (next == MAB_ATOM_LOAD(&q->tail)) {
        return false;
    }
    q->buf[h] = *msg;
    MAB_ATOM_STORE(&q->head, next);
    return true;
}

static inline bool mab_spsc_pop(mab_spsc_t *q, mab_msg_t *out)
{
    uint32_t t = MAB_ATOM_LOAD(&q->tail);
    if (t == MAB_ATOM_LOAD(&q->head)) {
        return false;
    }
    *out = q->buf[t];
    MAB_ATOM_STORE(&q->tail, (t + 1u) & (MAB_SPSC_CAP - 1u));
    return true;
}

#endif /* MAB_SPSC_H */
