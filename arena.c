#include "plan.h"

#include <stdlib.h>

/*
 * Sorted array of free half-open extents instead of a per-block bitmap.
 *
 * Every live handle (plus one free tail) needs at most one free segment of
 * its own when released, so the number of segments never exceeds IDS + 1.
 * Inspections count the segments examined by a request, matching the unit of
 * work a segment-based planner reports.
 */
struct Segment {
    uint32_t start;
    uint32_t length;
};

struct Arena {
    uint32_t capacity;
    uint32_t count;
    struct Segment free_list[IDS + 2];
};

Arena *arena_create(uint32_t capacity, Work *work) {
    Arena *arena = calloc(1, sizeof(*arena));
    if (arena) {
        arena->capacity = capacity;
        arena->count = 1;
        arena->free_list[0] = (struct Segment){0, capacity};
        work->storage = sizeof(*arena);
    }
    return arena;
}

void arena_destroy(Arena *arena) {
    free(arena);
}

static uint32_t align_up(uint32_t value, uint32_t align) {
    return (value + align - 1) & ~(align - 1);
}

uint32_t reserve(Arena *arena, uint32_t length, uint32_t align, Work *work) {
    if (length > arena->capacity) return MISSING;
    uint64_t checks = 0;
    for (uint32_t index = 0; index < arena->count; ++index) {
        ++checks;
        struct Segment segment = arena->free_list[index];
        uint32_t start = align_up(segment.start, align);
        uint32_t head = start - segment.start;
        if (head > segment.length || segment.length - head < length) continue;

        uint32_t tail = segment.length - head - length;
        if (head && tail) {
            /* Split into a free head and a free tail around the placement. */
            for (uint32_t move = arena->count; move > index + 1; --move) {
                arena->free_list[move] = arena->free_list[move - 1];
            }
            ++arena->count;
            arena->free_list[index] = (struct Segment){segment.start, head};
            arena->free_list[index + 1] = (struct Segment){start + length, tail};
        } else if (head) {
            arena->free_list[index] = (struct Segment){segment.start, head};
        } else if (tail) {
            arena->free_list[index] = (struct Segment){start + length, tail};
        } else {
            for (uint32_t move = index; move + 1 < arena->count; ++move) {
                arena->free_list[move] = arena->free_list[move + 1];
            }
            --arena->count;
        }
        work->inspections += checks;
        return start;
    }
    work->inspections += checks;
    return MISSING;
}

bool restore(Arena *arena, uint32_t start, uint32_t length, Work *work) {
    (void)work;
    if (length == 0) return true;
    uint32_t end = start + length;
    uint32_t position = 0;
    while (position < arena->count && arena->free_list[position].start < start) ++position;

    /* Merge with the predecessor when it ends exactly at this extent. */
    if (position > 0 && arena->free_list[position - 1].start +
                                arena->free_list[position - 1].length == start) {
        arena->free_list[position - 1].length += length;
        --position;
    } else {
        for (uint32_t move = arena->count; move > position; --move) {
            arena->free_list[move] = arena->free_list[move - 1];
        }
        ++arena->count;
        arena->free_list[position] = (struct Segment){start, length};
    }

    /* Merge with the successor when it begins exactly at this extent's end. */
    if (position + 1 < arena->count && arena->free_list[position + 1].start == end) {
        arena->free_list[position].length += arena->free_list[position + 1].length;
        for (uint32_t move = position + 1; move + 1 < arena->count; ++move) {
            arena->free_list[move] = arena->free_list[move + 1];
        }
        --arena->count;
    }
    return true;
}
