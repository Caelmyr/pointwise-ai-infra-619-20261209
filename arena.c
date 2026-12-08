#include "plan.h"

#include <stdlib.h>
#include <string.h>

struct Arena {
    uint32_t capacity;
    unsigned char used[];
};

Arena *arena_create(uint32_t capacity, Work *work) {
    size_t size = sizeof(Arena) + capacity;
    Arena *arena = calloc(1, size);
    if (arena) {
        arena->capacity = capacity;
        work->storage = size;
    }
    return arena;
}

void arena_destroy(Arena *arena) {
    free(arena);
}

uint32_t reserve(Arena *arena, uint32_t length, uint32_t align, Work *work) {
    if (length > arena->capacity) return MISSING;
    uint32_t start = 0;
    uint64_t checks = 0;
    while (start <= arena->capacity - length) {
        uint32_t at = start;
        while (at < start + length && !arena->used[at]) ++at;
        checks += at - start + (at < start + length);
        if (at == start + length) {
            memset(arena->used + start, 1, length);
            work->inspections += checks;
            return start;
        }
        start = (at + align) & ~(align - 1);
    }
    work->inspections += checks;
    return MISSING;
}

bool restore(Arena *arena, uint32_t start, uint32_t length, Work *work) {
    (void)work;
    memset(arena->used + start, 0, length);
    return true;
}
