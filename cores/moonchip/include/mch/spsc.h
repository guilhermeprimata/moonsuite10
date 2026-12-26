#ifndef MCH_SPSC_H
#define MCH_SPSC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(MCH_TARGET_FM1)
/* JieLi pi32v2 Clang lacks <stdatomic.h> __sync_val_compare_and_swap_4.
 * Single-core ARM/pi32v2 main-loop <-> audio-ISR SPSC uses volatile + compiler barrier. */
typedef volatile uint32_t mch_atomic_u32_t;
#define MCH_ATOM_INIT(v)     (v)
#define MCH_ATOM_LOAD(a)     (*(a))
#define MCH_ATOM_STORE(a, v) do { __asm__ volatile("" ::: "memory"); *(a) = (v); __asm__ volatile("" ::: "memory"); } while (0)
#else
#include <stdatomic.h>
typedef _Atomic uint32_t mch_atomic_u32_t;
#define MCH_ATOM_INIT(v)     (v)
#define MCH_ATOM_LOAD(a)     atomic_load_explicit((a), memory_order_acquire)
#define MCH_ATOM_STORE(a, v) atomic_store_explicit((a), (v), memory_order_release)
#endif

#define MCH_SPSC_CAP 64u /* power of 2 */

typedef struct {
    uint8_t  type;
    uint8_t  a;
    uint8_t  b;
    uint8_t  c;
    int32_t  i32;
    float    f32;
} mch_msg_t;

typedef struct {
    mch_msg_t        buf[MCH_SPSC_CAP];
    mch_atomic_u32_t head;
    mch_atomic_u32_t tail;
} mch_spsc_t;

static inline void mch_spsc_init(mch_spsc_t *q)
{
    MCH_ATOM_STORE(&q->head, 0u);
    MCH_ATOM_STORE(&q->tail, 0u);
}

static inline bool mch_spsc_push(mch_spsc_t *q, const mch_msg_t *msg)
{
    uint32_t h = MCH_ATOM_LOAD(&q->head);
    uint32_t next = (h + 1u) & (MCH_SPSC_CAP - 1u);
    if (next == MCH_ATOM_LOAD(&q->tail)) {
        return false;
    }
    q->buf[h] = *msg;
    MCH_ATOM_STORE(&q->head, next);
    return true;
}

static inline bool mch_spsc_pop(mch_spsc_t *q, mch_msg_t *out)
{
    uint32_t t = MCH_ATOM_LOAD(&q->tail);
    if (t == MCH_ATOM_LOAD(&q->head)) {
        return false;
    }
    *out = q->buf[t];
    MCH_ATOM_STORE(&q->tail, (t + 1u) & (MCH_SPSC_CAP - 1u));
    return true;
}

#endif /* MCH_SPSC_H */
