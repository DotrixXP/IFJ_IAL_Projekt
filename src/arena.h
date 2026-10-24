// arena.h
// IFJ_IAL_compiler, 18. 10. 2026
// Authors: Michal Knop (xknopmi00)
// Standard: C99
// Header file for arena memmory alocation

#ifndef ARENA_H
#define ARENA_H

#include <stddef.h>

typedef struct Arena Arena;

Arena* arena_init(size_t min_size);

void* arena_alloc(Arena* arena, size_t size);

void arena_reset(Arena* arena);

void arena_destroy(Arena* arena);

char* arena_strcpy(Arena* arena, const char* string);

#endif  // ARENA_H
