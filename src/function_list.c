// function_list.c
// IFJ_IAL_compiler, 21.10. 2026
// Authors: Matej Stanicek (xstanim00)
// Standard: C99
// Framework for function list

#include "function_list.h"

#include <stdlib.h>
#include <string.h>

#define ARRAY_INITIAL_SIZE 5

FunctionList* function_list_init(void) {
  FunctionList* new_list = (FunctionList*)malloc(sizeof(FunctionList));
  if (new_list == NULL) {
    return NULL;
  }

  new_list->data =
      (DynamicString*)malloc(ARRAY_INITIAL_SIZE * sizeof(DynamicString));
  if (new_list->data == NULL) {
    free(new_list);
    return NULL;
  }

  new_list->count = 0;
  new_list->capacity = ARRAY_INITIAL_SIZE;

  return new_list;
}

int function_list_add(FunctionList* list, const DynamicString function_name) {
  if (list == NULL ||
      (function_name.length > 0 && function_name.data == NULL)) {
    return EXIT_FAILURE;
  }

  if (list->count >= list->capacity) {
    size_t new_capacity = list->capacity * 2;
    DynamicString* new_data = (DynamicString*)realloc(
        list->data, new_capacity * sizeof(DynamicString));
    if (new_data == NULL) {
      return EXIT_FAILURE;
    }
    list->data = new_data;
    list->capacity = new_capacity;
  }

  DynamicString* new_string = &list->data[list->count];
  new_string->data = (char*)malloc(function_name.length + 1);
  if (new_string->data == NULL) {
    return EXIT_FAILURE;
  }

  if (function_name.length > 0) {
    memcpy(new_string->data, function_name.data, function_name.length);
  }
  new_string->data[function_name.length] = '\0';
  new_string->length = function_name.length;
  new_string->capacity = function_name.length + 1;

  list->count++;
  return EXIT_SUCCESS;
}

void function_list_free(FunctionList* list) {
  if (list == NULL) {
    return;
  }

  for (size_t i = 0; i < list->count; i++) {
    string_free(&list->data[i]);
  }

  free(list->data);
  free(list);
}
