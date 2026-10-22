// arena.c
// IFJ_IAL_compiler, 18. 10. 2026
// Authors: Michal Knop (xknopmi00)
// Standard: C99
// Implementation of arena memmory alocation

#include "arena.h"

#include <stddef.h>
#include <stdlib.h>

#define DEFAULT_CHUNK_SIZE (64 * 1024)
#define ALIGN (sizeof(void *))

typedef struct Chunk {
  struct Chunk *next;
  size_t chunk_size;
  size_t current;
  char data[];
} Chunk;

struct Arena {
  Chunk *current_chunk;
};

static Chunk *create_chunk(size_t min_size) {
  size_t size = (min_size > DEFAULT_CHUNK_SIZE) ? min_size : DEFAULT_CHUNK_SIZE;
  Chunk *new_chunk = malloc(sizeof(Chunk) + size);

  if (new_chunk) {
    new_chunk->current = 0;
    new_chunk->next = NULL;
    new_chunk->chunk_size = size;
  }

  return new_chunk;
}

Arena *arena_init(size_t min_size) {
  Arena *new_arena = malloc(sizeof(Arena));
  if (!new_arena) return NULL;
  new_arena->current_chunk = create_chunk(min_size);
  return new_arena;
}

void *arena_alloc(Arena *arena, size_t size) {
  if (!arena || size == 0) return NULL;
  size_t required = ((size + ALIGN - 1) / ALIGN) * ALIGN;

  if (!arena->current_chunk || arena->current_chunk->current + required >
                                   arena->current_chunk->chunk_size) {
    Chunk *new_chunk = create_chunk(required);
    if (!new_chunk) return NULL;

    new_chunk->next = arena->current_chunk;
    arena->current_chunk = new_chunk;
  }

  arena->current_chunk->current += required;
  return arena->current_chunk->data + arena->current_chunk->current - required;
}

void arena_destroy(Arena *arena) {
  if (!arena) return;

  Chunk *current = arena->current_chunk;

  while (current) {
    Chunk *next = current->next;
    free(current);
    current = next;
  }

  free(arena);
}

void arena_reset(Arena *arena) {
  if (!arena || !arena->current_chunk) return;

  Chunk *current = arena->current_chunk->next;

  while (current) {
    Chunk *next = current->next;
    free(current);
    current = next;
  }
  arena->current_chunk->current = 0;
  arena->current_chunk->next = NULL;
}
