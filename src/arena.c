// arena.c
// IFJ_IAL_compiler, 18. 10. 2026
// Authors: Michal Knop (xknopmi00)
// Standard: C99
// Implementation of arena memory allocation

#include "arena.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define DEFAULT_CHUNK_SIZE (16 * 1024)

/**
 * @union MaxAlign
 * @brief Union that serves the same purpose as max_align_t in C11. Its members
 * are never accessed.
 */
typedef union {
  long l;
  long long ll;
  double d;
  long double ld;
  void* p;
  void (*fp)(void);
} MaxAlign;

// Alignment of MaxAlign. Equivalent of _Alignof(MaxAlign) in C11.
#define ALIGN       \
  (offsetof(        \
      struct {      \
        char c;     \
        MaxAlign u; \
      },            \
      u))

/**
 * @typedef Chunk
 * @brief Struct that represents one chunk. Allocated chunks create a singly
 * linked list, where most recent allocation is at the start.
 *
 */
typedef struct Chunk {
  struct Chunk* next;
  size_t chunk_size;
  size_t current;
  MaxAlign data[];
} Chunk;

struct Arena {
  Chunk* current_chunk;
};

/**
 * @brief Creates a new chunk based on given size.
 *
 * @note Real size of allocated chunk is max(min_size, 16 KiB) rounded up to the
 * alignment.
 *
 * @param min_size Minimum size of the chunk
 * @return Pointer to the created chunk, NULL if min_size is too large or if
 * allocation failed.
 */
static Chunk* create_chunk(size_t min_size) {
  if (SIZE_MAX - sizeof(Chunk) - (ALIGN - 1) < min_size) return NULL;

  size_t required =
      (min_size > DEFAULT_CHUNK_SIZE) ? min_size : DEFAULT_CHUNK_SIZE;
  required = ((required + ALIGN - 1) / ALIGN) * ALIGN;
  Chunk* new_chunk = malloc(sizeof(Chunk) + required);

  if (new_chunk) {
    new_chunk->current = 0;
    new_chunk->next = NULL;
    new_chunk->chunk_size = required;
  }

  return new_chunk;
}

Arena* arena_init(size_t min_size) {
  Arena* new_arena = malloc(sizeof(Arena));
  if (!new_arena) return NULL;
  new_arena->current_chunk = create_chunk(min_size);
  if (!new_arena->current_chunk) {
    free(new_arena);
    return NULL;
  }
  return new_arena;
}

void* arena_alloc(Arena* arena, size_t size) {
  if (!arena || size == 0) return NULL;
  if (SIZE_MAX - (ALIGN - 1) < size) return NULL;

  size_t required = ((size + ALIGN - 1) / ALIGN) * ALIGN;

  if (!arena->current_chunk || required > (arena->current_chunk->chunk_size -
                                           arena->current_chunk->current)) {
    Chunk* new_chunk = create_chunk(required);
    if (!new_chunk) return NULL;

    new_chunk->next = arena->current_chunk;
    arena->current_chunk = new_chunk;
  }

  arena->current_chunk->current += required;
  return (char*)arena->current_chunk->data + arena->current_chunk->current -
         required;
}

void arena_destroy(Arena* arena) {
  if (!arena) return;

  Chunk* current = arena->current_chunk;

  while (current) {
    Chunk* next = current->next;
    free(current);
    current = next;
  }

  free(arena);
}

void arena_reset(Arena* arena) {
  if (!arena || !arena->current_chunk) return;

  Chunk* current = arena->current_chunk->next;

  while (current) {
    Chunk* next = current->next;
    free(current);
    current = next;
  }
  arena->current_chunk->current = 0;
  arena->current_chunk->next = NULL;
}

char* arena_strcpy(Arena* arena, const char* string) {
  if (!string) return NULL;
  size_t len = strlen(string) + 1;
  char* copy = (char*)arena_alloc(arena, len);

  if (copy) memcpy(copy, string, len);
  return copy;
}
