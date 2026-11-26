// dynamic_string.h
// IFJ_IAL_compiler, 9.10. 2026
// Authors: Dominik Pazdera (xpazded00)
// Standard: C99
// Dynamic string implementation for IFJ26 language.

#ifndef DYNAMIC_STRING_H
#define DYNAMIC_STRING_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
  char* data;
  size_t length;
  size_t capacity;
} DynamicString;

/**
 * @brief Creates a new DynamicString with the capacity specified.
 *
 * @param self
 * @param capacity
 * @return int32_t
 */
int32_t string_new(DynamicString* self, size_t capacity);

/**
 * @brief Returns the last character in the DynamicString.
 *
 * @param self
 * @return char
 */
char string_get_last(const DynamicString* self);

/**
 * @brief Frees the memory of DynamicString
 *
 * @param self
 */
void string_free(DynamicString* self);

/**
 * @brief Appends a string to the DynamicString
 *
 * @param self
 * @param str
 * @return int32_t
 */
int32_t string_append(DynamicString* self, const char* str);

#endif  // DYNAMIC_STRING_H
