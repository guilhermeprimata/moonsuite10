#ifndef MNB_SPSC_H
#define MNB_SPSC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(MNB_TARGET_FM1)
/* JieLi pi32v2 Clang lacks <stdatomic.h> __sync_val_compare_and_swap_4.
 * Single-core ARM/pi32v2 main-loop <-> audio-ISR SPSC uses volatile + compiler barrier. */
typedef volatile uint32_t mnb_atomic_u32_t;
#define MNB_ATOM_INIT(v)     (v)
#define MNB_ATOM_LOAD(a)     (*(a))
#define MNB_ATOM_STORE(a, v) do { __asm__ volatile("" ::: "memory"); *(a) = (v); __asm__ volatile("" ::: "memory"); } while (0)
#else
#include <stdatomic.h>
typedef _Atomic uint32_t mnb_atomic_u32_t;
#define MNB_ATOM_INIT(v)     (v)
#define MNB_ATOM_LOAD(a)     atomic_load_explicit((a), memory_order_acquire)
#define MNB_ATOM_STORE(a, v) atomic_store_explicit((a), (v), memory_order_release)
#endif

#define MNB_SPSC_CAP 64u /* power of 2 */

typedef struct {
    uint8_t  type;
    uint8_t  a;
    uint8_t  b;
    uint8_t  c;
    int32_t  i32;
    float    f32;
} mnb_msg_t;

typedef struct {
    mnb_msg_t        buf[MNB_SPSC_CAP];
    mnb_atomic_u32_t head;
    mnb_atomic_u32_t tail;
} mnb_spsc_t;

static inline void mnb_spsc_init(mnb_spsc_t *q)
{
    MNB_ATOM_STORE(&q->head, 0u);
    MNB_ATOM_STORE(&q->tail, 0u);
}

static inline bool mnb_spsc_push(mnb_spsc_t *q, const mnb_msg_t *msg)
{
    uint32_t h = MNB_ATOM_LOAD(&q->head);
    uint32_t next = (h + 1u) & (MNB_SPSC_CAP - 1u);
    if (next == MNB_ATOM_LOAD(&q->tail)) {
        return false;
    }
    q->buf[h] = *msg;
    MNB_ATOM_STORE(&q->head, next);
    return true;
}

static inline bool mnb_spsc_pop(mnb_spsc_t *q, mnb_msg_t *out)
{
    uint32_t t = MNB_ATOM_LOAD(&q->tail);
    if (t == MNB_ATOM_LOAD(&q->head)) {
        return false;
    }
    *out = q->buf[t];
    MNB_ATOM_STORE(&q->tail, (t + 1u) & (MNB_SPSC_CAP - 1u));
    return true;
}

#endif /* MNB_SPSC_H */
