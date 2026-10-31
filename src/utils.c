#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "types.h"

void terminate(ErrorType error_type, const char* message) {
  switch (error_type) {
    case ERRROR_LEXICAL:
      printf("Lexical error: %s\n", message);
      break;
    default:
      printf("Unknown error: %s\n", message);
      break;
  }
  exit(EXIT_FAILURE);
}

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
