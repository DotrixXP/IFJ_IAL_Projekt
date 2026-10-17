// stack.h
// IFJ_IAL_compiler, 17.10. 2026
// Authors: Matej Stanicek (xstanim00)
// Standard: C99
// Header for stack abstract class

#ifndef STACK_H__
#define STACK_H__

#include <stdbool.h>

typedef struct stack_class stack_class;
typedef struct stack_item {
    int data; // TODO: placeholder for the proper struct
} stack_item;

stack_class *stack_init();
void stack_destroy(stack_class *stack);

stack_item *create_stack_item();
void destroy_stack_item(stack_item *item);

bool stack_push(stack_class *stack, stack_item *item);
bool stack_pop(stack_class *stack, stack_item *item);

#endif
