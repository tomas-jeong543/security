#include <assert.h>
#include "l2_core/lifetime_internal.h"
#include "l2_core/process/pcb.h"
#include "l3_services/service_types.h"
#include "common/units.h"

int main(void)
{
    Lifetime obj = {0};
    assert(!life_publish(&obj) && !life_put(&obj));
    assert(life_prepare(&obj) && !life_acquire(&obj));
    assert(life_cancel(&obj) && life_prepare(&obj));
    assert(life_publish(&obj) && !life_cancel(&obj));
    assert(life_acquire(&obj) && life_acquire(&obj));
    assert(life_request_destroy(&obj) && life_request_destroy(&obj));
    assert(!life_acquire(&obj) && !life_retire(&obj, true));
    assert(life_put(&obj) && !life_can_retire(&obj));
    assert(life_put(&obj) && !life_put(&obj));
    assert(life_can_retire(&obj) && !life_retire(&obj, false));
    assert(life_retire(&obj, true) && life_prepare(&obj));
    assert(life_publish(&obj) && !life_can_retire(&obj));
    obj.refs = UINT32_MAX;
    assert(!life_acquire(&obj) && obj.refs == UINT32_MAX);
    assert(FILE_DESCRIPTOR_INVALID.value != 0 && BLOCK_ID_INVALID.value != 0);
    return 0;
}
