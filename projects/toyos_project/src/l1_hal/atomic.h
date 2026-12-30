#ifndef HAL_ATOMIC_H
#define HAL_ATOMIC_H
/* Naturally aligned 32-bit words in normal RAM. GCC builtins retain the
 * relaxed/acquire/release compiler ordering contract; exchange lives in NASM. */
static inline unsigned atomic_load_relaxed(const unsigned *p) { return __atomic_load_n(p, __ATOMIC_RELAXED); }
static inline unsigned atomic_load_acquire(const unsigned *p) { return __atomic_load_n(p, __ATOMIC_ACQUIRE); }
static inline void atomic_store_release(unsigned *p, unsigned v) { __atomic_store_n(p, v, __ATOMIC_RELEASE); }
#endif
