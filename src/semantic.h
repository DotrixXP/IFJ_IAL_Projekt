// semantic.h
// IFJ_IAL_compiler, 03.11. 2026
// Authors: Dominik Pazdera (xpazded00)
// Standard: C99
// Header for semantic analysis

#ifndef SEMANTIC_H
#define SEMANTIC_H
#include "ast.h"
#include "symtable.h"

/**
 * @brief Function for performing semantic analysis on the AST. If an error is
 * found, the function exits the program with an correspoing error code.
 *
 * @param ast_tree Output from parser
 * @param symtable Empty symbol table
 */
void semantic_analyze(Ast* ast_tree, SymTable* symtable);

#endif  // SEMANTIC_H
