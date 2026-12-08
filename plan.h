#ifndef SCRATCH_PLAN_H
#define SCRATCH_PLAN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define IDS 4096u
#define MAX_UNITS (1u << 20)
#define MISSING UINT32_MAX
#define PLAN_ERROR (UINT32_MAX - 1)

typedef struct {
    uint64_t inspections;
    size_t storage;
} Work;

typedef struct Arena Arena;
Arena *arena_create(uint32_t capacity, Work *work);
void arena_destroy(Arena *arena);
uint32_t reserve(Arena *arena, uint32_t length, uint32_t align, Work *work);
bool restore(Arena *arena, uint32_t start, uint32_t length, Work *work);

typedef struct {
    uint32_t start, length;
    uint32_t count;
} Backing;

typedef struct {
    uint32_t start, length, group;
    bool live;
} Lease;

typedef struct {
    Lease handles[IDS];
    Backing backing[IDS];
    uint32_t available[IDS];
    uint32_t available_count;
} Ledger;

typedef enum { PLACE, SPILL, INVALID, VIEW, USE, END, ERROR } State;
typedef struct { State state; uint32_t start, length; } Receipt;

void start_ledger(Ledger *ledger);
void register_backing(Ledger *ledger, uint32_t id, uint32_t start, uint32_t length);
Receipt allocate(Ledger *ledger, Arena *arena, Work *work, uint32_t id, uint32_t size, uint32_t align);
Receipt alias(Ledger *ledger, uint32_t id, uint32_t parent, uint32_t skip, uint32_t length);
Receipt use(const Ledger *ledger, uint32_t id);
Receipt close_lease(Ledger *ledger, Arena *arena, Work *work, uint32_t id);
void report(FILE *output, uint32_t id, Receipt receipt);

bool keyword(FILE *input, const char *expected);
bool token(FILE *input, char *buffer, unsigned length);
bool integer(FILE *input, int lower, int upper, int *result);
bool end_of_input(FILE *input);

#endif
