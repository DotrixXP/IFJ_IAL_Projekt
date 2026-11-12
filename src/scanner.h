// scanner.h
// IFJ_IAL_compiler, 11.10. 2026
// Authors: Michal Knop (xknopmi00), Dominik Pazdera (xpazded00),
// Matej Stanicek (xstanim00)
// Standard: C99
// Header for scanner.c

#ifndef SCANNER_H
#define SCANNER_H

#include "function_list.h"
#include "types.h"

FunctionList *scanner_get_function_list(void);
void scanner_free_function_list(void);
void scanner_free_stack(void);
Token get_next_token(void);

#endif  // SCANNER_H
