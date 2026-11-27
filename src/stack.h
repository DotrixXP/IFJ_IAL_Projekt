// stack.h
// IFJ_IAL_compiler, 17.10. 2026
// Authors: Matej Stanicek (xstanim00), Dominik Pazdera (xpazded00)
// Standard: C99
// Header for stack abstract class

#ifndef STACK_H__
#define STACK_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "hashtable.h"

typedef enum { ITEM_KIND_INT, ITEM_KIND_HASH_TABLE } StackItemKind;

typedef struct StackItem {
  StackItemKind kind;
  union {
    int64_t int_value;
    HashTable* table_value;  // Not owned by the stack
  } type;
} StackItem;

typedef struct Stack {
  size_t size;        // Size of the stack
  size_t top;         // Index of the top item
  StackItem** items;  // Array of items
} Stack;

/**
 * @brief Initializes a new stack.
 *
 * @return Pointer to the new stack, or NULL if allocation fails.
 */
Stack* stack_init(void);

/**
 * @brief Destroys a stack and all items it contains.
 *
 * @param stack Pointer to the stack to destroy; NULL is allowed.
 */
void stack_destroy(Stack* stack);

/**
 * @brief Creates a new stack item holding an integer.
 *
 * @param value The value to store in the new stack item.
 * @return Pointer to the new stack item, or NULL if allocation fails.
 */
StackItem* create_int_stack_item(int64_t value);

/**
 * @brief Creates a new stack item holding a hash table pointer.
 *
 * The stack item does not take ownership of the table.
 *
 * @param table The table to store in the new stack item.
 * @return Pointer to the new stack item, or NULL if allocation fails.
 */
StackItem* create_table_stack_item(HashTable* table);

/**
 * @brief Destroys a stack item.
 *
 * @param item Pointer to the stack item to destroy; NULL is allowed.
 */
void destroy_stack_item(StackItem* item);

/**
 * @brief Pushes an item onto the stack.
 *
 * @param stack Pointer to the stack.
 * @param item Pointer to the item to push.
 * @return true on success, false if an argument is NULL or allocation fails.
 */
bool stack_push(Stack* stack, StackItem* item);

/**
 * @brief Pops the top item from the stack.
 *
 * The item is copied to the provided output object and its allocated stack
 * storage is freed.
 *
 * @param stack Pointer to the stack.
 * @return true on success, false if an argument is NULL or the stack is empty.
 */
bool stack_pop(Stack* stack);

/**
 * @brief Copies the top item without removing it.
 *
 * @param stack Pointer to the stack.
 * @param item Output object that receives the top item.
 * @return true on success, false if an argument is NULL or the stack is empty.
 */
bool stack_peek(const Stack* stack, StackItem* item);

#endif  // STACK_H__
