// arena.h
// IFJ_IAL_compiler, 18. 10. 2026
// Authors: Michal Knop (xknopmi00)
// Standard: C99
// Header file for arena memory allocation

#ifndef ARENA_H
#define ARENA_H

#include <stddef.h>

/**
 * @class Arena
 * @brief Head of the chunk list
 *
 */
typedef struct Arena Arena;

/**
 * @brief Initializes and allocates arena.
 *
 * @note Real size of allocated arena is max(min_size, default chunk size)
 * rounded up to the alignment.
 *
 * @param min_size Minimum size of the first chunk
 * @return Pointer to the initialized arena, NULL if allocation failed or
 * min_size was too large
 */
Arena* arena_init(size_t min_size);

/**
 * @brief Allocates a chunk of memory from arena.
 *
 * @note Memory is aligned for any type (same as malloc) and is not zeroed
 *
 * @param arena Arena to allocate from
 * @param size Size of allocated space
 * @return Void pointer to the allocated space, NULL if allocation failed, arena
 * is NULL, size is 0 or size was too large
 */
void* arena_alloc(Arena* arena, size_t size);

/**
 * @brief Discards all previous allocations allocated in arena. All chunks are
 * freed except the most recent.
 *
 * @param arena Pointer to the arena that has to be reset
 */
void arena_reset(Arena* arena);

/**
 * @brief Frees the whole arena including all pointers that have been previously
 * allocated in it, arena must not be used afterwards.
 *
 * @param arena Pointer to the arena
 */
void arena_destroy(Arena* arena);

/**
 * @brief Creates a deep copy of given string including '\0'.
 *
 * @param arena Pointer to the arena where the string should be stored
 * @param string String to be copied
 * @return Pointer to the copied string in arena, NULL if string or arena is
 * NULL or allocation failed
 */
char* arena_strcpy(Arena* arena, const char* string);

#endif  // ARENA_H
