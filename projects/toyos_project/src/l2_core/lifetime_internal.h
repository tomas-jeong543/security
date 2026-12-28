#ifndef TOYOS_L2_LIFETIME_INTERNAL_H
#define TOYOS_L2_LIFETIME_INTERNAL_H
#include <stdbool.h>
#include <stdint.h>

/* Manager-private, embedded only in shared objects. Caller serializes ALL
 * transitions, lookup and reuse under the same owner protection. No callbacks.
 * refs counts retained clients, not the manager's ownership or static borrows. */
typedef enum { LIFE_UNUSED, LIFE_PREPARED, LIFE_LIVE, LIFE_PENDING } LifeState;
typedef struct { LifeState state; uint32_t refs; } Lifetime;

static inline bool life_prepare(Lifetime *life)
{
    if (life->state != LIFE_UNUSED || life->refs) return false;
    life->state = LIFE_PREPARED;
    return true;
}

/* Creator owes rollback until successful publication under the owner lock. */
static inline bool life_cancel(Lifetime *life)
{
    if (life->state != LIFE_PREPARED) return false;
    life->state = LIFE_UNUSED;
    return true;
}

static inline bool life_publish(Lifetime *life)
{
    if (life->state != LIFE_PREPARED) return false;
    life->state = LIFE_LIVE;
    return true;
}

static inline bool life_acquire(Lifetime *life)
{
    if (life->state != LIFE_LIVE || life->refs == UINT32_MAX) return false;
    ++life->refs;
    return true;
}

static inline bool life_put(Lifetime *life)
{
    if ((life->state != LIFE_LIVE && life->state != LIFE_PENDING) || !life->refs)
        return false;
    --life->refs;
    return true;
}

static inline bool life_request_destroy(Lifetime *life)
{
    if (life->state != LIFE_LIVE && life->state != LIFE_PENDING) return false;
    life->state = LIFE_PENDING;
    return true;
}

/* Check after destroy, final put, and owner-specific events such as unmap.
 * Manager must independently verify no active stack, mappings or waiters. */
static inline bool life_can_retire(const Lifetime *life)
{
    return life->state == LIFE_PENDING && life->refs == 0;
}

/* Only after successful teardown. Slot generation is the owner's responsibility. */
static inline bool life_retire(Lifetime *life, bool teardown_complete)
{
    if (!teardown_complete || !life_can_retire(life)) return false;
    life->state = LIFE_UNUSED;
    return true;
}
#endif
