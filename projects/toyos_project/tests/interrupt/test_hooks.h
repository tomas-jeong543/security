#ifndef TOYOS_INTERRUPT_TEST_HOOKS_H
#define TOYOS_INTERRUPT_TEST_HOOKS_H
#include <stdint.h>
/* Test builds only (-DTOYOS_INTERRUPT_TEST). No public runtime API.
 * TODO-04-3b: seed both words while IF=0; invoke reader hook once between
 * low and second-high reads, passing the zero-based optimistic attempt. */
void ie_test_seed_ticks(uint32_t high, uint32_t low);
void ie_test_snapshot_hook(unsigned attempt);
#endif
