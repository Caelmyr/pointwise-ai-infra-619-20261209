#include "plan.h"
#include <inttypes.h>

Receipt allocate(Ledger *ledger, Arena *arena, Work *work, uint32_t id, uint32_t size, uint32_t align) {
    if (ledger->handles[id].live || !size || !align || (align & (align - 1))) return (Receipt){INVALID, 0, 0};
    uint32_t start = reserve(arena, size, align, work);
    if (start == PLAN_ERROR) return (Receipt){ERROR, 0, 0};
    if (start == MISSING) {
        /* A spill has no local address and creates no local handle. */
        return (Receipt){SPILL, 0, 0};
    }
    register_backing(ledger, id, start, size);
    return (Receipt){PLACE, start, size};
}

void report(FILE *output, uint32_t id, Receipt receipt) {
    static const char *const label[] = {"place", "spill", "invalid", "view", "use", "end"};
    fprintf(output, "%s %" PRIu32, label[receipt.state], id);
    if (receipt.state == PLACE || receipt.state == VIEW || receipt.state == USE) {
        fprintf(output, " %" PRIu32 " %" PRIu32, receipt.start, receipt.length);
    }
    fputc('\n', output);
}
