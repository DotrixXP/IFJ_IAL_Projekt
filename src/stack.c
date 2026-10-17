// stack.c
// IFJ_IAL_compiler, 17.10. 2026
// Authors: Matej Stanicek (xstanim00)
// Standard: C99
// Framework for the stack abstract class

#include "stack.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

#define STACK_INITIAL_SIZE 10

struct stack_class {
    size_t size; // Size of the stack
    size_t top; // Index of the top item
    stack_item **items; // Array of items
};

/**
 * @brief Initializes a new stack
 *
 * @return Pointer to the new stack
 */
stack_class *stack_init() {
    stack_class *stack = (stack_class *)malloc(sizeof(stack_class));
    if (stack == NULL) {
        return NULL;
    }

    stack->size = STACK_INITIAL_SIZE;
    stack->top = 0;
    stack->items = (stack_item **)malloc(stack->size * sizeof(stack_item *));
    if (stack->items == NULL) {
        free(stack);
        return NULL;
    }

    return stack;
}

/**
 * @brief Destroys a stack
 *
 * @param stack Pointer to the stack to destroy
 */
void stack_destroy(stack_class *stack) {
    if (stack != NULL) {
        for (size_t i = 0; i < stack->top; i++) {
            destroy_stack_item(stack->items[i]);
        }

        free(stack->items);
        free(stack);
    }
}

/**
 * @brief Creates a new stack item
 *
 * @return Pointer to the new stack item
 */
stack_item *create_stack_item() {
    stack_item *item = (stack_item *)malloc(sizeof(stack_item));
    if (item == NULL) {
        return NULL;
    }

    item->data = 0; // TODO: placeholder for the proper struct

    return item;
}

/**
 * @brief Destroys a stack item
 *
 * @param item Pointer to the stack item to destroy
 */
void destroy_stack_item(stack_item *item) {
    if (item != NULL) {
        free(item);
    }
}

/**
 * @brief Pushes an item onto the stack
 *
 * @param stack Pointer to the stack
 * @param item Pointer to the item to push
 * @return true on success, false on error
 */
bool stack_push(stack_class *stack, stack_item *item) {
    if (stack == NULL || item == NULL) {
        return false;
    }

    if (stack->top >= stack->size) {
        size_t new_size = stack->size * 2;
        stack_item **new_items = (stack_item **)realloc(stack->items, new_size * sizeof(stack_item *));
        if (new_items == NULL) {
            // TODO decide what here, wipe whole stack?
            return false;
        }

        stack->items = new_items;
        stack->size = new_size;
    }

    stack->items[stack->top++] = item;
    return true;
}

/**
 * @brief Pops an item from the stack
 *
 * @param stack Pointer to the stack
 * @param item Pointer to the item to pop
 * @return true on success, false on error
 */
bool stack_pop(stack_class *stack, stack_item *item) {
    if (stack == NULL || item == NULL || stack->top == 0) {
        return false;
    }

    *item = *(stack->items[--stack->top]);
    destroy_stack_item(stack->items[stack->top]);
    return true;
}
