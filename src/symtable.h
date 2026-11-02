#ifndef SYMTABLE_H
#define SYMTABLE_H

#include "hashtable.h"

#define DEFAULT_SCOPE_CAPACITY 128

typedef struct {
  HashTable* global_table;
  HashTable* scopes[DEFAULT_SCOPE_CAPACITY];
} SymTable;

/* Creates all tables; returns NULL without leaking memory on failure. */
SymTable* symtable_init(void);

/* Frees table storage, including partially initialized tables; accepts NULL.
 * Keys and values remain owned by the caller, as with ht_drop(). */
void symtable_free(SymTable* symtable);

#endif  // SYMTABLE_H
