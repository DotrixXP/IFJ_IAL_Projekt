// hashtable.h
// IFJ_IAL_compiler, 27. 10. 2026
// Authors: Dominik Pazdera (xpazded00)
// Standard: C99
// Header file for hash table implementation.

#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <stdbool.h>
#include <stddef.h>

typedef enum { SLOT_EMPTY, SLOT_OCCUPIED, SLOT_TOMBSTONE } HashTableSlotStatus;

typedef struct {
  char* key;
  void* value;
  HashTableSlotStatus status;
} HashTableSlot;

typedef struct {
  HashTableSlot* slots;
  size_t capacity;
  size_t size;
} HashTable;

/**
 * @brief Function that initializes hash table with specified initial capacity.
 *
 * @param ht hashtable to be initialized
 * @param initial_capacity initial capacity of hashtable
 * @return true if initialization was succesful
 * @return false if allocation of the slots failed or initial_capacity is 0
 */
bool ht_init(HashTable* ht, size_t initial_capacity);

/**
 * @brief Function that frees the memory of the hashtable
 *
 * @param ht pointer to the hashtable to be freed
 */
void ht_drop(HashTable* ht);

/**
 * @brief Function that inserts a key value pair to the hashtable
 *
 * @param ht hashtable to insert to
 * @param key key for the value
 * @param value value for the key
 */
bool ht_insert(HashTable* ht, const char* key, void* value);

/**
 * @brief Function for searching the hashtable
 *
 * @param ht Hashtable to search in
 * @param key Key to search for
 * @return HashTableSlot* Pointer to the slot with the key, or NULL if not found
 */
HashTableSlot* ht_search(HashTable* ht, const char* key);

/**
 * @brief Removes the specified value-key pair from the hashtable.
 *
 * @param ht Hashtable to remove from
 * @param key Key to remove
 */
void ht_remove(HashTable* ht, const char* key);

#endif  // HASHTABLE_H
