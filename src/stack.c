// stack.c
// IFJ_IAL_compiler, 17.10. 2026
// Authors: Matej Stanicek (xstanim00)
// Standard: C99
// Framework for the stack abstract class

#include "stack.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#define STACK_INITIAL_SIZE 10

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

static StackItem *alloc_stack_item(StackItemKind kind) {
    StackItem *item = (StackItem *)malloc(sizeof(StackItem));
    if (item == NULL) {
        return NULL;
    }

    item->kind = kind;

    return item;
}

StackItem *create_int_stack_item(int64_t value) {
    StackItem *item = alloc_stack_item(ITEM_KIND_INT);
    if (item != NULL) {
        item->type.int_value = value;
    }

    return item;
}

StackItem *create_table_stack_item(HashTable *table) {
    StackItem *item = alloc_stack_item(ITEM_KIND_HASH_TABLE);
    if (item != NULL) {
        item->type.table_value = table;
    }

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
            return false;
        }

        stack->items = new_items;
        stack->size = new_size;
    }

    stack->items[stack->top++] = item;
    return true;
}

bool stack_pop(Stack *stack) {
    if (stack == NULL || stack->top == 0) {
        return false;
    }

    destroy_stack_item(stack->items[--stack->top]);
    return true;
}

bool stack_peek(const Stack *stack, StackItem *item) {
    if (stack == NULL || item == NULL || stack->top == 0) {
        return false;
    }

    *item = *(stack->items[stack->top - 1]);
    return true;
}