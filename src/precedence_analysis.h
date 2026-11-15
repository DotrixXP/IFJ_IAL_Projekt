// prcedence_analysis.h
// IFJ_IAL_compiler, 9.11.2026
// Authors: Ondrej Absolon (xabsolo00)
// Standard: C99
// Header for prcedence_analysis.c

#ifndef EXPRESSION_PARSER_H
#define EXPRESSION_PARSER_H

#include "ast.h"
#include "parser_private.h"

/**
 * @brief Parses an expression through precedence analysis into an AstNode tree.
 * @param parser Pointer to parser
 * @return returns the AstNode tree created from the expression
 */
AstNode* parse_expression(Parser* parser);

#endif  // EXPRESSION_PARSER_H