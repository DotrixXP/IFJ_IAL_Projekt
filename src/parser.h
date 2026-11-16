// parser.h
// IFJ_IAL_compiler, 10. 11. 2026
// Authors: Michal Knop (xknopmi00)
// Standard: C99
// Public header file for parser

#ifndef PARSER_H
#define PARSER_H
#include "ast.h"

AstNode* parse_program(Ast* ast);
#endif  // PARSER_H
