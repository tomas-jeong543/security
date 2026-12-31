#ifndef TOYOS_SRC_L2_CORE_INTERRUPT_DESCRIPTORS_H
#define TOYOS_SRC_L2_CORE_INTERRUPT_DESCRIPTORS_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "l2_core/core_types.h"

/* v0.4 interface candidate (not a runtime implementation). Own runtime GDT/TSS/DF TSS descriptor contents; HAL loads them; boot GDT lifetime respected.
 * Allowed clients/dependencies: see docs/INTERFACES_v0.4.md. */
typedef enum {
    DESCRIPTOR_OK = 0,
    DESCRIPTOR_INVALID_ARG = -1,
    DESCRIPTOR_NOT_READY = -2,
    DESCRIPTOR_BAD_STATE = -3,
    DESCRIPTOR_NOT_IMPLEMENTED = -127
} DescriptorResult;

/* Boot, IF off, PG=0; install kernel/user segments and normal/DF TSS, emergency stack; bind final directory before PG. */
DescriptorResult descriptors_init(VirtAddr initial_stack, VirtAddr df_stack);
/* Read-only readiness query; false until GDT/segments/TR are installed. */
bool descriptors_is_ready(void);
/* Boot before paging; install verified kernel directory in emergency TSS. */
DescriptorResult descriptors_bind_df_directory(PhysAddr directory);

#endif

