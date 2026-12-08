#include "plan.h"

#include <string.h>

void start_ledger(Ledger *ledger) {
    memset(ledger, 0, sizeof(*ledger));
    ledger->available_count = IDS;
    for (uint32_t id = 0; id < IDS; ++id) ledger->available[id] = id;
}

void register_backing(Ledger *ledger, uint32_t id, uint32_t start, uint32_t length) {
    uint32_t group = ledger->available[--ledger->available_count];
    ledger->backing[group] = (Backing){start, length, 1};
    ledger->handles[id] = (Lease){start, length, group, true};
}

Receipt alias(Ledger *ledger, uint32_t id, uint32_t parent, uint32_t skip, uint32_t length) {
    Lease source = ledger->handles[parent];
    if (ledger->handles[id].live || !source.live || source.group == MISSING || !length || skip > source.length || length > source.length - skip) {
        return (Receipt){INVALID, 0, 0};
    }
    ledger->handles[id] = (Lease){source.start + skip, length, source.group, true};
    ++ledger->backing[source.group].count;
    return (Receipt){VIEW, source.start + skip, length};
}

Receipt use(const Ledger *ledger, uint32_t id) {
    Lease lease = ledger->handles[id];
    return lease.live ? (Receipt){USE, lease.start, lease.length} : (Receipt){INVALID, 0, 0};
}

Receipt close_lease(Ledger *ledger, Arena *arena, Work *work, uint32_t id) {
    Lease *lease = &ledger->handles[id];
    if (!lease->live || lease->group == MISSING) return (Receipt){INVALID, 0, 0};
    Backing *backing = &ledger->backing[lease->group];
    /* Ending a name closes only this borrow; views pin the full extent. */
    lease->live = false;
    if (--backing->count == 0) {
        if (!restore(arena, backing->start, backing->length, work)) {
            return (Receipt){ERROR, 0, 0};
        }
        ledger->available[ledger->available_count++] = lease->group;
    }
    return (Receipt){END, 0, 0};
}
