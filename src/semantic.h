// semantic.h
// IFJ_IAL_compiler, 03.11. 2026
// Authors: Dominik Pazdera (xpazded00)
// Standard: C99
// Header for semantic analysis

#ifndef SEMANTIC_H
#define SEMANTIC_H
#include "ast.h"
#include "symtable.h"

void semantic_analyze(Ast* ast_tree, SymTable* symtable);

#endif // SEMANTIC_H
