// dynamic_string.c
// IFJ_IAL_compiler, 9.10. 2026
// Authors: Dominik Pazdera (xpazded00)
// Standard: C99
// Dynamic string implementation for IFJ26 language.

#include "dynamic_string.h"

#include <stdlib.h>
#include <string.h>

int32_t string_new(DynamicString* self, size_t capacity) {
  self->data = malloc(capacity);
  if (!self->data) {
    return -1;
  }
  self->length = 0;
  self->capacity = capacity;
  self->data[0] = '\0';
  return 0;
}

void string_free(DynamicString* self) {
  free(self->data);
  self->data = NULL;
  self->length = 0;
  self->capacity = 0;
}

char string_get_last(const DynamicString* self) {
  if (self->length > 0) {
    return self->data[self->length - 1];
  }
  return '\0';
}

int32_t string_append(DynamicString* self, const char* str) {
  size_t new_length = self->length + strlen(str);
  if (new_length >= self->capacity) {
    size_t str_length = strlen(str);
    size_t new_capacity = self->capacity + str_length + 1;
    char* new_data = realloc(self->data, new_capacity);
    if (!new_data) {
      return -1;
    }
    self->data = new_data;
    self->capacity = new_capacity;
  }
  strcat(self->data, str);
  self->length = new_length;
  return 0;
}
