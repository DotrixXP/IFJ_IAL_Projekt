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

struct Stack {
    size_t size; // Size of the stack
    size_t top; // Index of the top item
    StackItem **items; // Array of items
};

Stack *stack_init(void) {
    Stack *stack = (Stack *)malloc(sizeof(Stack));
    if (stack == NULL) {
        return NULL;
    }

    stack->size = STACK_INITIAL_SIZE;
    stack->top = 0;
    stack->items = (StackItem **)malloc(stack->size * sizeof(StackItem *));
    if (stack->items == NULL) {
        free(stack);
        return NULL;
    }

    return stack;
}

void stack_destroy(Stack *stack) {
    if (stack != NULL) {
        for (size_t i = 0; i < stack->top; i++) {
            destroy_stack_item(stack->items[i]);
        }

        free(stack->items);
        free(stack);
    }
}

StackItem *create_stack_item() {
    StackItem *item = (StackItem *)malloc(sizeof(StackItem));
    if (item == NULL) {
        return NULL;
    }

    item->data = 0; // TODO: placeholder for the proper struct

    return item;
}

void destroy_stack_item(StackItem *item) {
    if (item != NULL) {
        free(item);
    }
}

bool stack_push(Stack *stack, StackItem *item) {
    if (stack == NULL || item == NULL) {
        return false;
    }

    if (stack->top >= stack->size) {
        size_t new_size = stack->size * 2;
        StackItem **new_items = (StackItem **)realloc(stack->items, new_size * sizeof(StackItem *));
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

bool stack_pop(Stack *stack, StackItem *item) {
    if (stack == NULL || item == NULL || stack->top == 0) {
        return false;
    }

    *item = *(stack->items[--stack->top]);
    destroy_stack_item(stack->items[stack->top]);
    return true;
}

bool stack_peek(const Stack *stack, StackItem *item) {
    if (stack == NULL || item == NULL || stack->top == 0) {
        return false;
    }

    *item = *(stack->items[stack->top - 1]);
    return true;
}
