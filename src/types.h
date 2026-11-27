// types.h
// IFJ_IAL_compiler, 23. 10. 2026
// Authors: Michal Knop (xknopmi00), Dominik Pazdera (xpazded00)
// Standard: C99
// Data types for ast, parser, codegen and scanner

#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
  TYPE_UNKNOWN,
  TYPE_INT,
  TYPE_DOUBLE,
  TYPE_STRING,
  TYPE_UNIT,
  TYPE_BOOL,
  TYPE_ANY
} DataType;

/**
 * @brief Enumeration of all possible token types. Generated from IFJ
 * specification by a Gemini 3.8 Flash with prompt "Vytvoř mi enum tokenů
 * typedef enum {} TokenType;
 *
 */
typedef enum {
  TOKEN_EOF,
  TOKEN_EOL,
  TOKEN_INDENT,
  TOKEN_DEDENT,
  TOKEN_ERROR,
  TOKEN_LIT_INT,
  TOKEN_LIT_DOUBLE,
  TOKEN_LIT_STRING,
  TOKEN_IDENTIFIER,
  TOKEN_AT_MAIN,
  TOKEN_KW_DEF,
  TOKEN_KW_VAL,
  TOKEN_KW_VAR,
  TOKEN_KW_IF,
  TOKEN_KW_THEN,
  TOKEN_KW_ELSE,
  TOKEN_KW_WHILE,
  TOKEN_KW_DO,
  TOKEN_KW_RETURN,
  TOKEN_KW_IMPORT,
  TOKEN_KW_INT,
  TOKEN_KW_DOUBLE,
  TOKEN_KW_STRING,
  TOKEN_KW_UNIT,
  TOKEN_KW_BOOLEAN,
  TOKEN_KW_TRUE,
  TOKEN_KW_FALSE,
  TOKEN_ASSIGN,
  TOKEN_PLUS,
  TOKEN_MINUS,
  TOKEN_MULTIPLY,
  TOKEN_DIVIDE,
  TOKEN_NOT,
  TOKEN_AND,
  TOKEN_OR,
  TOKEN_EQ,
  TOKEN_NEQ,
  TOKEN_LT,
  TOKEN_LTE,
  TOKEN_GT,
  TOKEN_GTE,
  TOKEN_LPAREN,
  TOKEN_RPAREN,
  TOKEN_COLON,
  TOKEN_COMMA,
  TOKEN_SEMICOLON,
  TOKEN_DOT,
  TOKEN_UNDERSCORE,
} TokenType;

/**
 * @brief Union for storing data associated with a token.
 *
 */
typedef union {
  int64_t int_value;
  double fp_value;
  char* str_value;
  bool bool_value;
} TokenValue;

typedef struct {
  TokenValue value;
  TokenType type;
  size_t line;
  size_t horizontal_pos;
} Token;

#endif  // TYPES_H
