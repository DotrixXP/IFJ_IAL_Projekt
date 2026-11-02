#include "symtable.h"

#include <stdlib.h>

#define INITIAL_TABLE_CAPACITY 16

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

SymTable* symtable_init(void) {
  SymTable* symtable = malloc(sizeof(*symtable));
  if (!symtable) {
    return NULL;
  }
  
  // Uncreated tables stay NULL so partial initialization uses normal cleanup.
  *symtable = (SymTable){0};

  symtable->global_table = table_create();
  if (!symtable->global_table) {
    symtable_free(symtable);
    return NULL;
  }

  for (size_t i = 0; i < DEFAULT_SCOPE_CAPACITY; i++) {
    symtable->scopes[i] = table_create();
    if (!symtable->scopes[i]) {
      symtable_free(symtable);
      return NULL;
    }
  }

  return symtable;
}

void symtable_free(SymTable* symtable) {
  if (!symtable) {
    return;
  }

  if (symtable->global_table) {
    ht_drop(symtable->global_table);
    free(symtable->global_table);
  }

  for (size_t i = 0; i < DEFAULT_SCOPE_CAPACITY; i++) {
    if (symtable->scopes[i]) {
      ht_drop(symtable->scopes[i]);
      free(symtable->scopes[i]);
    }
  }
  free(symtable);
}
