// symtable.c
// IFJ_IAL_compiler, 2. 11. 2026
// Authors: Dominik Pazdera (xpazded00)
// Standard: C99
// Implementation of symbol table.

#include "symtable.h"

#include <stdio.h>
#include <stdlib.h>

#include "hashtable.h"
#include "stack.h"

#define INITIAL_TABLE_CAPACITY 16

FunctionSymbol* symtable_check_entrypoint(SymTable* symtable,
                                          ErrorCode* error) {
  if (!symtable || !symtable->global_table || !error) {
    if (error) *error = ERR_COMPILER_INTERNAL;
    return NULL;
  }

  uint32_t main_count = 0;
  FunctionSymbol* entrypoint = NULL;
  for (size_t i = 0; i < symtable->global_table->capacity; i++) {
    HashTableSlot* slot = &symtable->global_table->slots[i];
    if (slot->status == SLOT_OCCUPIED && slot->value) {
      FunctionSymbol* func = (FunctionSymbol*)slot->value;
      if (func->is_main) {
        main_count++;
        if (!entrypoint) {
          entrypoint = func;
        }
      }
    }
  }

  if (main_count == 0) {
    *error = ERR_SEMANTIC_UNDEF;
    return NULL;
  }

  if (main_count > 1) {
    *error = ERR_SEMANTIC_REDEF;
    return NULL;
  }

  if (entrypoint->params_count != 0) {
    *error = ERR_SEMANTIC_ARGUMENTS;
    return NULL;
  }

  return entrypoint;
}

static char* alloc_codegen_buffer(Arena* arena, size_t size) {
  return arena ? arena_alloc(arena, size) : malloc(size);
}

static char* format_var_codegen_name(Arena* arena, const char* var_name) {
  if (var_name == NULL) {
    return NULL;
  }
  static size_t uid = 0;
  size_t current_uid = uid++;
  int len = snprintf(NULL, 0, "%s$%zu", var_name, current_uid);
  if (len < 0) {
    return NULL;
  }
  char* codegen_name = alloc_codegen_buffer(arena, (size_t)len + 1);
  if (codegen_name == NULL) {
    return NULL;
  }
  snprintf(codegen_name, (size_t)len + 1, "%s$%zu", var_name, current_uid);
  return codegen_name;
}

static char* format_func_codegen_name(Arena* arena, const char* func_name) {
  if (func_name == NULL) {
    return NULL;
  }
  int len = snprintf(NULL, 0, "func$%s", func_name);
  if (len < 0) {
    return NULL;
  }
  char* codegen_name = alloc_codegen_buffer(arena, (size_t)len + 1);
  if (codegen_name == NULL) {
    return NULL;
  }
  snprintf(codegen_name, (size_t)len + 1, "func$%s", func_name);
  return codegen_name;
}

char* make_var_codegen_name(const char* var_name) {
  return format_var_codegen_name(NULL, var_name);
}

char* arena_make_var_codegen_name(Arena* arena, const char* var_name) {
  if (arena == NULL) {
    return NULL;
  }
  return format_var_codegen_name(arena, var_name);
}

char* make_func_codegen_name(const char* func_name) {
  return format_func_codegen_name(NULL, func_name);
}

char* arena_make_func_codegen_name(Arena* arena, const char* func_name) {
  if (arena == NULL) {
    return NULL;
  }
  return format_func_codegen_name(arena, func_name);
}

static HashTable* table_create(void) {
  HashTable* table = malloc(sizeof(*table));
  if (!table) {
    return NULL;
  }

  if (!ht_init(table, INITIAL_TABLE_CAPACITY)) {
    free(table);
    return NULL;
  }

  return table;
}

VariableSymbol* symtable_lookup_variable_current(const SymTable* st,
                                                 const char* name) {
  if (st->scopes->top == 0) return NULL;
  StackItem* item = st->scopes->items[st->scopes->top - 1];
  if (item->kind != ITEM_KIND_HASH_TABLE) return NULL;
  HashTableSlot* slot = ht_search(item->type.table_value, name);
  return slot ? (VariableSymbol*)slot->value : NULL;
}

VariableSymbol* symtable_lookup_variable(const SymTable* st, const char* name) {
  // Search from the most inner scope to the most outer one
  for (size_t i = st->scopes->top; i-- > 0;) {
    StackItem* item = st->scopes->items[i];
    if (item->kind != ITEM_KIND_HASH_TABLE) continue;
    HashTableSlot* slot = ht_search(item->type.table_value, name);
    if (slot && slot->value) return (VariableSymbol*)slot->value;
  }
  return NULL;
}

SymTable* symtable_init(void) {
  SymTable* symtable = malloc(sizeof(*symtable));
  if (!symtable) {
    return NULL;
  }

  *symtable = (SymTable){0};
  symtable->next_uid = 1;
  symtable->global_table = table_create();
  if (!symtable->global_table) {
    symtable_free(symtable);
    return NULL;
  }

  symtable->scopes = stack_init();
  if (!symtable->scopes) {
    symtable_free(symtable);
    return NULL;
  }

  return symtable;
}

bool symtable_enter_new_scope(SymTable* symtable) {
  HashTable* new_scope = table_create();
  if (!new_scope) {
    return false;
  }

  StackItem* item = create_table_stack_item(new_scope);
  if (!item || !stack_push(symtable->scopes, item)) {
    destroy_stack_item(item);
    ht_drop(new_scope);
    free(new_scope);
    return false;
  }

  return true;
}

void symtable_leave_scope(SymTable* symtable) {
  StackItem item;
  if (!stack_peek(symtable->scopes, &item)) {
    return;
  }
  if (item.kind == ITEM_KIND_HASH_TABLE && item.type.table_value) {
    ht_drop(item.type.table_value);
    free(item.type.table_value);
  }
  stack_pop(symtable->scopes);
}

bool symtable_insert_global_function(SymTable* symtable,
                                     FunctionSymbol* function) {
  return ht_insert(symtable->global_table, function->normalized_name, function);
}

bool symtable_insert_function(SymTable* symtable, FunctionSymbol* function) {
  StackItem top_item;
  if (!stack_peek(symtable->scopes, &top_item) ||
      top_item.kind != ITEM_KIND_HASH_TABLE) {
    return false;
  }

  return ht_insert(top_item.type.table_value, function->normalized_name,
                   function);
}

bool symtable_insert_variable(SymTable* symtable, VariableSymbol* variable) {
  StackItem top_item;
  if (!stack_peek(symtable->scopes, &top_item) ||
      top_item.kind != ITEM_KIND_HASH_TABLE) {
    return false;
  }
  return ht_insert(top_item.type.table_value, variable->name, variable);
}

bool symtable_query_function(const SymTable* symtable, const char* name,
                             FunctionSymbol* out_function) {
  FunctionSymbol* func = symtable_lookup_function(symtable, name);
  if (!func) {
    return false;
  }
  *out_function = *func;
  return true;
}

FunctionSymbol* symtable_lookup_function(const SymTable* symtable,
                                         const char* name) {
  if (!symtable || !symtable->global_table || !name) {
    return NULL;
  }

  HashTableSlot* slot = ht_search(symtable->global_table, name);
  if (slot && slot->value) {
    return (FunctionSymbol*)slot->value;
  }

  char* normalized_name = make_func_codegen_name(name);
  if (!normalized_name) {
    return NULL;
  }
  slot = ht_search(symtable->global_table, normalized_name);
  free(normalized_name);
  if (slot && slot->value) {
    return (FunctionSymbol*)slot->value;
  }

  return NULL;
}

bool symtable_query_variable(const SymTable* symtable, const char* name,
                             VariableSymbol* out_variable) {
  StackItem top_item;
  if (!stack_peek(symtable->scopes, &top_item) ||
      top_item.kind != ITEM_KIND_HASH_TABLE) {
    return false;
  }
  HashTableSlot* slot = ht_search(top_item.type.table_value, name);
  if (slot && slot->value) {
    *out_variable = *(VariableSymbol*)slot->value;
    return true;
  }

  return false;
}

void symtable_free(SymTable* symtable) {
  if (!symtable) {
    return;
  }

  if (symtable->global_table) {
    ht_drop(symtable->global_table);
    free(symtable->global_table);
  }

  if (symtable->scopes) {
    StackItem item;
    while (stack_peek(symtable->scopes, &item)) {
      if (item.kind == ITEM_KIND_HASH_TABLE && item.type.table_value) {
        ht_drop(item.type.table_value);
        free(item.type.table_value);
      }
      stack_pop(symtable->scopes);
    }
    stack_destroy(symtable->scopes);
  }
  free(symtable);
}
