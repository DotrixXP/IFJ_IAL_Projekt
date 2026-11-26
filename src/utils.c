// utils.c
// IFJ_IAL_compiler, 18. 10. 2026
// Authors: Dominik Pazdera (xpazded00)
// Standard: C99
// Utility implementations for the IFJ26 compiler.

#include "utils.h"

#include <string.h>

#include "types.h"

typedef struct {
  const char* lexeme;
  TokenType type;
} Keyword;

TokenType keyword_token(const char* lexeme) {
  static const Keyword keywords[] = {
      {"@main", TOKEN_AT_MAIN},    {"def", TOKEN_KW_DEF},
      {"val", TOKEN_KW_VAL},       {"var", TOKEN_KW_VAR},
      {"if", TOKEN_KW_IF},         {"then", TOKEN_KW_THEN},
      {"else", TOKEN_KW_ELSE},     {"while", TOKEN_KW_WHILE},
      {"do", TOKEN_KW_DO},         {"return", TOKEN_KW_RETURN},
      {"import", TOKEN_KW_IMPORT}, {"Int", TOKEN_KW_INT},
      {"Double", TOKEN_KW_DOUBLE}, {"String", TOKEN_KW_STRING},
      {"Unit", TOKEN_KW_UNIT},     {"Boolean", TOKEN_KW_BOOLEAN},
      {"true", TOKEN_KW_TRUE},     {"false", TOKEN_KW_FALSE},
  };

  if (lexeme == NULL) {
    return TOKEN_IDENTIFIER;
  }

  for (size_t i = 0; i < sizeof(keywords) / sizeof(keywords[0]); i++) {
    if (strcmp(lexeme, keywords[i].lexeme) == 0) {
      return keywords[i].type;
    }
  }

  return TOKEN_IDENTIFIER;
}
