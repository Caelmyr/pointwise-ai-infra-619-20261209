#include "plan.h"

#include <inttypes.h>
#include <string.h>

static bool number(FILE *input, uint32_t min, uint32_t max, uint32_t *value) {
    int parsed;
    if (!integer(input, (int)min, (int)max, &parsed)) return false;
    *value = (uint32_t)parsed;
    return true;
}

static bool command(FILE *input, Ledger *ledger, Arena *arena, Work *work) {
    char verb[8];
    uint32_t id, length, align, parent, skip;
    if (!token(input, verb, sizeof(verb)) || !number(input, 0, IDS - 1, &id)) return false;
    Receipt result;
    if (!strcmp(verb, "new")) {
        if (!number(input, 0, MAX_UNITS, &length) || !number(input, 0, MAX_UNITS, &align)) return false;
        result = allocate(ledger, arena, work, id, length, align);
    } else if (!strcmp(verb, "view")) {
        if (!number(input, 0, IDS - 1, &parent) || !number(input, 0, MAX_UNITS, &skip) ||
            !number(input, 0, MAX_UNITS, &length)) return false;
        result = alias(ledger, id, parent, skip, length);
    } else if (!strcmp(verb, "use")) {
        result = use(ledger, id);
    } else if (!strcmp(verb, "end")) {
        result = close_lease(ledger, arena, work, id);
    } else {
        return false;
    }
    if (result.state == ERROR) return false;
    report(stdout, id, result);
    return true;
}

static bool batch(FILE *input, bool stats) {
    uint32_t tag, capacity, commands;
    if (!keyword(input, "plan") || !number(input, 0, 99999999, &tag) ||
        !number(input, 0, MAX_UNITS, &capacity) || !number(input, 0, 1000000, &commands)) return false;
    Work work = {0};
    Arena *arena = arena_create(capacity, &work);
    if (!arena) return false;
    Ledger ledger;
    start_ledger(&ledger);
    printf("plan %" PRIu32 "\n", tag);
    for (uint32_t index = 0; index < commands; ++index) {
        if (!command(input, &ledger, arena, &work)) {
            arena_destroy(arena);
            return false;
        }
    }
    arena_destroy(arena);
    if (stats) {
        fprintf(stderr, "plan %" PRIu32 " units %" PRIu32 " actions %" PRIu32
                        " inspected %" PRIu64 " arena_bytes %zu\n",
                tag, capacity, commands, work.inspections, work.storage);
    }
    return true;
}

static bool process(FILE *input, bool stats) {
    uint32_t count;
    if (!keyword(input, "batches") || !number(input, 0, 1000000, &count)) return false;
    for (uint32_t index = 0; index < count; ++index) {
        if (!batch(input, stats)) return false;
    }
    return end_of_input(input);
}

int main(int argc, char **argv) {
    if (argc < 2 || argc > 3 || (argc == 3 && strcmp(argv[2], "--stats"))) {
        fputs("usage: scratch-plan INPUT [--stats]\n", stderr);
        return 2;
    }
    FILE *input = strcmp(argv[1], "-") ? fopen(argv[1], "rb") : stdin;
    if (!input) {
        perror(argv[1]);
        return 2;
    }
    bool ok = process(input, argc == 3);
    if (input != stdin) fclose(input);
    if (!ok || fflush(stdout) == EOF) {
        fputs("incomplete scratch plan\n", stderr);
        return 2;
    }
    return 0;
}
