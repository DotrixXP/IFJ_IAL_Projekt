// function_list.h
// IFJ_IAL_compiler, 21.10. 2026
// Authors: Matej Stanicek (xstanim00)
// Standard: C99
// Header for function list

#include <stdlib.h>

#include "dynamic_string.h"

#ifndef FUNCTION_LIST_H__
#define FUNCTION_LIST_H__

typedef struct {
  DynamicString* data;
  size_t count;
  size_t capacity;
} FunctionList;

FunctionList* function_list_init(void);
int function_list_add(FunctionList* list, const DynamicString function_name);
void function_list_free(FunctionList* list);

#endif  // FUNCTION_LIST_H__
