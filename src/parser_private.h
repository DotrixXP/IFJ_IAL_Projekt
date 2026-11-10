// parser_private.h
// IFJ_IAL_compiler, 10. 11. 2026
// Authors: Michal Knop (xknopmi00)
// Standard: C99
// Private header file for parser

#ifndef PARSER_PRIVATE_H
#include <stdbool.h>

#include "ast.h"
#include "parser.h"
#include "types.h"

typedef struct {
  Ast* ast;
  Token current;
  Token next;
  bool next_valid;
} Parser;

/**
 * @brief Loads next token into current, if next is valid sets it as current and
 * invalidates next.
 *
 * @param parser Pointer to parser.
 */
void parser_next(Parser* parser);
/**
 * @brief Loads another token from scanner and stores it as next. Sets
 * next_valid as true
 *
 * @param parser Pointer to parser.
 * @return next token if next_valid was false before call, if next was valid -
 * NULL / next without loading another token from scanner (TBD)
 */
const Token parser_peek(Parser* parser);
/**
 * @brief Checks current token if it matches type. Terminates with error 2 if it
 * desnt. After check loads next token.
 *
 * @param parser Pointer to parser.
 * @param type Type of token to be expected.
 */
void parser_expect(Parser* parser, TokenType type);
/**
 * @brief Checks current token if it matches type. Terminates with error 2 if it
 * desnt. Does not load next token.
 *
 * @param parser Pointer to parser.
 * @param type Type of token to be checked.
 */
void parser_check(Parser* parser, TokenType type);
/**
 * @brief Parses function call with recursive descent.
 *
 * @param parser Pointer to parser.
 * @return Filled AST_NODE_CALL node.
 */
AstNode* parse_func_call(Parser* parser);
/**
 * @brief Parses expresion with precedence analysis
 *
 * @param parser Pointer to parser.
 * @return AstNode to a expresion tree.
 */
AstNode* parse_expr(Parser* parser);
#endif  // PARSER_PRIVATE_H
