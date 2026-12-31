#include "descriptors.h"

/* TODO: replace each fail-closed placeholder after the component DD.
 * Unimplemented results preserve all supplied outputs; direct operations trap.
 * This file is checked separately and NEVER linked into the baseline image. */

DescriptorResult descriptors_init(VirtAddr initial_stack, VirtAddr df_stack)
{
    (void)initial_stack;
    (void)df_stack;
    /* TODO(DESCRIPTOR): descriptors_init — Boot, IF off, PG=0; install kernel/user segments and normal/DF TSS, emergency stack; bind final directory before PG. */
    return DESCRIPTOR_NOT_IMPLEMENTED;
}

DescriptorResult descriptors_bind_df_directory(PhysAddr directory)
{
    (void)directory;
    /* TODO(DESCRIPTOR): descriptors_bind_df_directory — Boot before paging; install verified kernel directory in emergency TSS. */
    return DESCRIPTOR_NOT_IMPLEMENTED;
}



bool descriptors_is_ready(void)
{
    return false; /* Fail closed until the real manager publishes ready. */
}
