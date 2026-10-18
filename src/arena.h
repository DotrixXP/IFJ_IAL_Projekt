// arena.h
// IFJ_IAL_compiler, 18. 10. 2026
// Authors: Michal Knop (xknopmi00)
// Standard: C99
// Header file for arena memmory alocation

#ifndef ARENA_H
#define ARENA_H

#include <stddef.h>

typedef struct Arena arena_t;

arena_t *arena_init(size_t min_size);

void *arena_alloc(arena_t *arena, size_t size);

void arena_reset(arena_t *arena);

void arena_destroy(arena_t *arena);

#endif  // ARENA_H
