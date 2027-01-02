#ifndef TOYOS_INTERRUPT_TEST_HOOKS_H
#define TOYOS_INTERRUPT_TEST_HOOKS_H
#include <stdint.h>
#include <stdbool.h>
#include "l2_core/interrupt/frame.h"
#include "l2_core/interrupt/descriptors.h"
/* Test builds only (-DTOYOS_INTERRUPT_TEST). No public runtime API.
 * TODO-04-3b: seed both words while IF=0; invoke reader hook once between
 * low and second-high reads, passing the zero-based optimistic attempt. */
void ie_test_seed_ticks(uint32_t high, uint32_t low);
void ie_test_snapshot_hook(unsigned attempt);
/* Read-only copy of the private FaultRecord, only in test builds.
 * Return false until the record is valid; never expose an internal pointer. */
typedef struct {
    InterruptFrame frame;
    uint8_t cpl;
    bool has_user_tail, has_cr2;
    uint32_t user_esp, user_ss, cr2;
} IeTestFaultSnapshot;
bool ie_test_fault_snapshot(IeTestFaultSnapshot *out);
void ie_test_encode_descriptor(uint8_t out[8], uint32_t base, uint32_t limit,
                               uint8_t access, uint8_t flags);
DescriptorResult ie_test_initialize_tss(VirtAddr initial_stack, VirtAddr df_stack,
                                        uint8_t normal[104], uint8_t df[104]);
#endif
