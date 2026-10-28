// scanner.h
// IFJ_IAL_compiler, 11.10. 2026
// Authors: Michal Knop (xknopmi00), Dominik Pazdera (xpazded00), Matej Stanicek (xstanim00)
// Standard: C99
// Header for scanner.c

#ifndef SCANNER_H
#define SCANNER_H

/**
 * @brief Enumeration of all possible token types. Generated from IFJ
specification by a Gemini 3.8 Flash with prompt "Vytvoř mi enum tokenů
typedef enum {} TokenType;""
 *
 */
#include <stddef.h>
#include <stdint.h>

#include "function_list.h"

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
  TOKEN_ASSIGN,
  TOKEN_PLUS,
  TOKEN_MINUS,
  TOKEN_MULTIPLY,
  TOKEN_DIVIDE,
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
} TokenType;

typedef enum {
    EOL_FORBIDDEN,
    EOL_OPTIONAL,
    EOL_REQUIRED
} EOLFlag;

/**
 * @brief Union for storing data asociated with a token.
 * 
 */
typedef union {
    int64_t int_value;
    double fp_value;
    char* str_value;
} TokenValue;

typedef struct {
    TokenValue value;
    TokenType type;
    size_t line;
    size_t horizontal_pos;
} Token;

FunctionList *scanner_get_function_list(void);
void scanner_free_function_list(void);
void scanner_free_stack(void);
Token get_next_token(EOLFlag eol_flag);

#endif  // SCANNER_H