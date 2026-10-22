// stack.h
// IFJ_IAL_compiler, 17.10. 2026
// Authors: Matej Stanicek (xstanim00), Dominik Pazdera (xpazded00)
// Standard: C99
// Header for stack abstract class

#ifndef STACK_H__
#define STACK_H__

#include <stdbool.h>

typedef struct Stack Stack;
typedef struct StackItem {
    int data; // TODO: placeholder for the proper struct
} StackItem;

/**
 * @brief Initializes a new stack.
 *
 * @return Pointer to the new stack, or NULL if allocation fails.
 */
Stack *stack_init(void);

/**
 * @brief Destroys a stack and all items it contains.
 *
 * @param stack Pointer to the stack to destroy; NULL is allowed.
 */
void stack_destroy(Stack *stack);

/**
 * @brief Creates a new stack item.
 *
 * @return Pointer to the new stack item, or NULL if allocation fails.
 */
StackItem *create_stack_item(void);

/**
 * @brief Destroys a stack item.
 *
 * @param item Pointer to the stack item to destroy; NULL is allowed.
 */
void destroy_stack_item(StackItem *item);

/**
 * @brief Pushes an item onto the stack.
 *
 * @param stack Pointer to the stack.
 * @param item Pointer to the item to push.
 * @return true on success, false if an argument is NULL or allocation fails.
 */
bool stack_push(Stack *stack, StackItem *item);

/**
 * @brief Pops the top item from the stack.
 *
 * The item is copied to the provided output object and its allocated stack
 * storage is freed.
 *
 * @param stack Pointer to the stack.
 * @param item Output object that receives the popped item.
 * @return true on success, false if an argument is NULL or the stack is empty.
 */
bool stack_pop(Stack *stack, StackItem *item);

/**
 * @brief Copies the top item without removing it.
 *
 * @param stack Pointer to the stack.
 * @param item Output object that receives the top item.
 * @return true on success, false if an argument is NULL or the stack is empty.
 */
bool stack_peek(const Stack *stack, StackItem *item);

#endif // STACK_H__
