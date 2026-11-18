// parser.h
// IFJ_IAL_compiler, 10. 11. 2026
// Authors: Michal Knop (xknopmi00)
// Standard: C99
// Public header file for parser

#ifndef PARSER_H
#define PARSER_H
#include "ast.h"

/**
 * @brief Starts the parsing process. Initializes parser and sets ast root.
 *
 * @note Ast must be zeroed with Ast ast = {0}; before calling parse_program.
 *
 * @param ast Pointer to ast.
 */
void parse_program(Ast* ast);
#endif  // PARSER_H
