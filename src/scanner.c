// scanner.c
// IFJ_IAL_compiler, 9.10. 2026
// Authors: Michal Knop (xknopmi00), Dominik Pazdera (xpazded00), Matej Stanicek (xstanim00)
// Standard: C99 Lexical Analyzer for IFJ26 language.

#include "scanner.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "dynamic_string.h"
#include "function_list.h"
#include "utils.h"

typedef enum {
  STATE_START,
  STATE_IDENTIFIER_OR_KEYWORD,
  STATE_INT,
  STATE_DOUBLE,
  STATE_STRING,
  STATE_LINE_COMMENT,
  STATE_BLOCK_COMMENT,
  STATE_SLASH,
  STATE_ASSIGN,
  STATE_MAIN,
  STATE_LESS,
  STATE_GREATER,
  STATE_STRING_ESCAPE,
  STATE_BLOCK_COMMENT_STAR,

} ScannerState;

static size_t current_line = 1;
static size_t current_horizontal_pos = 0;

static FunctionList* function_list = NULL;
static bool expecting_func_identifier = false;

FunctionList* scanner_get_function_list(void) {
  return function_list;
}

void scanner_free_function_list(void) {
  if (function_list != NULL) {
    function_list_free(function_list);
    function_list = NULL;
  }
}

static Token create_token(TokenType type, size_t line, size_t vertical_pos) {
  Token token;
  token.type = type;
  token.line = line;
  token.vertical_pos = vertical_pos;
  token.value.int_value = 0;
  return token;
}

static int read_character(void) {
  int character = getchar();
  if (character != EOF) {
    current_horizontal_pos++;
  }
  return character;
}

static void unget_character(int character) {
  if (character != EOF) {
    ungetc(character, stdin);
    current_horizontal_pos--;
  }
}

static Token create_eol_token(EOLFlag eol_flag) {
  if (eol_flag == EOL_FORBIDDEN) {
    terminate(ERRROR_LEXICAL, "Unexpected end of line");
  }

  size_t line = current_line;
  size_t vertical_pos = current_horizontal_pos;

  current_line++;
  current_horizontal_pos = 0;

  return create_token(TOKEN_EOL, line, vertical_pos);
}

Token get_next_token(EOLFlag eol_flag) {
  static ScannerState block_comment_state = STATE_START;
  ScannerState state = block_comment_state;
  DynamicString token_buffer;
  while (1) {
    int character = read_character();

    switch (state) {
      case STATE_START:
        if (character == EOF) {
          return create_token(TOKEN_EOF, current_line, current_horizontal_pos);
        }

        if (character > 127) {
          terminate(ERRROR_LEXICAL, "Non-ASCII character");
        }

        if (character == ' ') {
          continue;
        }

        if (eol_flag == EOL_REQUIRED &&
            character != '\n' &&
            character != '/') {
          terminate(ERRROR_LEXICAL, "Expected end of line");
        }
        
        // Specific tokens
        if (character == '\n') {
          if (eol_flag == EOL_FORBIDDEN) {
            terminate(ERRROR_LEXICAL, "Unexpected end of line");
          }
          current_line++;
          int comment_vertical_pos = 0;
          comment_vertical_pos = current_horizontal_pos;
          current_horizontal_pos = 0;
          return create_token(TOKEN_EOL, current_line - 1,
                              comment_vertical_pos);
        }
        if (character == '+') {
          return create_token(TOKEN_PLUS, current_line, current_horizontal_pos);
        }
        if (character == '-') {
          return create_token(TOKEN_MINUS, current_line, current_horizontal_pos);
        }
        if (character == '*') {
          return create_token(TOKEN_MULTIPLY, current_line,
                              current_horizontal_pos);
        }
        if (character == '(') {
          return create_token(TOKEN_LPAREN, current_line, current_horizontal_pos);
        }
        if (character == ')') {
          return create_token(TOKEN_RPAREN, current_line, current_horizontal_pos);
        }
        if (character == ',') {
          return create_token(TOKEN_COMMA, current_line, current_horizontal_pos);
        }
        if (character == '.') {
          return create_token(TOKEN_DOT, current_line, current_horizontal_pos);
        }
        if (character == ';') {
          return create_token(TOKEN_SEMICOLON, current_line,
                              current_horizontal_pos);
        }
        if (character == ':') {
          return create_token(TOKEN_COLON, current_line, current_horizontal_pos);
        }

        if (character == '/') {
          state = STATE_SLASH;
          continue;
        }

        if (character == '=') {
          state = STATE_ASSIGN;
          continue;
        }

        if (isdigit(character)) {
          if (string_new(&token_buffer, 16) != 0) {
            terminate(INTERNAL_ERROR,
                      "Failed to allocate memory for token buffer");
          }
          if (string_append(&token_buffer, (char[]){character, '\0'}) != 0) {
            terminate(INTERNAL_ERROR, "Failed to append to token buffer");
          }
          state = STATE_INT;
          continue;
        }

        if (isalpha(character) || character == '_') {
          if (string_new(&token_buffer, 16) != 0) {
            terminate(INTERNAL_ERROR,
                      "Failed to allocate memory for token buffer");
          }
          const char first_char[2] = {character, '\0'};
          if (string_append(&token_buffer, first_char) != 0) {
            terminate(INTERNAL_ERROR, "Failed to append to token buffer");
          }
          state = STATE_IDENTIFIER_OR_KEYWORD;
          continue;
        }

        if (character == '"') {
          if (string_new(&token_buffer, 16) != 0) {
            terminate(INTERNAL_ERROR,
                      "Failed to allocate memory for token buffer");
          }
          state = STATE_STRING;
          continue;
        }

        if (character == '<') {
          state = STATE_LESS;
          continue;
        }

        if (character == '>') {
          state = STATE_GREATER;
          continue;
        }

        if (character == '@') {
          state = STATE_MAIN;
          continue;
        }

        if (character == '!') {
          char next_character = read_character();
          if (next_character == '=') {
            return create_token(TOKEN_NEQ, current_line, current_horizontal_pos);
          } else {
            terminate(ERRROR_LEXICAL, "Invalid character after '!'");
          }
          continue;
        }

        terminate(ERRROR_LEXICAL, "Invalid character");
        break;
      case STATE_STRING_ESCAPE: {
        char escape_char;

        switch (character) {
          case 'n':
            escape_char = '\n';
            break;
          case 'r':
            escape_char = '\r';
            break;
          case 't':
            escape_char = '\t';
            break;
          case '"':
            escape_char = '"';
            break;
          case '\\':
            escape_char = '\\';
            break;
          default:
            terminate(ERRROR_LEXICAL, "Invalid escape sequence");
            continue;
        }

        const char escape_sequence[2] = {escape_char, '\0'};
        if (string_append(&token_buffer, escape_sequence) != 0) {
          terminate(INTERNAL_ERROR, "Failed to append to token buffer");
        }
        state = STATE_STRING;
        continue;
      }
      case STATE_IDENTIFIER_OR_KEYWORD:
        if (isalnum(character) || character == '_') {
          const char identifier_part[2] = {character, '\0'};
          if (string_append(&token_buffer, identifier_part) != 0) {
            terminate(INTERNAL_ERROR, "Failed to append to token buffer");
          }
          continue;
        }
        unget_character(character);
        TokenType type = keyword_token(token_buffer.data);
        Token token = create_token(type, current_line, current_horizontal_pos);

        if (type == TOKEN_IDENTIFIER) {
          token.value.str_value = token_buffer.data;

          if (expecting_func_identifier) {
            if (function_list == NULL) {
              function_list = function_list_init();
              if (function_list == NULL) {
                terminate(INTERNAL_ERROR, "Failed to initialize function list");
              }
            }

            if (function_list_add(function_list, token_buffer) !=
                EXIT_SUCCESS) {
              terminate(INTERNAL_ERROR, "Failed to add function name to list");
            }

            expecting_func_identifier = false;
          }
        } else {
          if (type == TOKEN_KW_DEF) {
            expecting_func_identifier = true;
          }

          string_free(&token_buffer);
        }

        return token;
      case STATE_INT:
        if (isalpha(character)) {
          terminate(ERRROR_LEXICAL, "Invalid character in integer literal");
        }

        if (character == EOF || character == '\n' || character == ' ' ||
            character == '+' || character == '-' || character == '*' ||
            character == '/' || character == '(' || character == ')' ||
            character == ',' || character == ';' || character == ':' ||
            character == '=' || character == '<' || character == '>' ||
            character == '!') {
          unget_character(character);
          Token token =
              create_token(TOKEN_LIT_INT, current_line, current_horizontal_pos);
          token.value.int_value = strtoll(token_buffer.data, NULL, 10);
          string_free(&token_buffer);
          return token;
        } else if (character == '.') {
          state = STATE_DOUBLE;
          if (string_append(&token_buffer, ".") != 0) {
            terminate(INTERNAL_ERROR, "Failed to append to token buffer");
          }
          continue;
        } else if (isdigit(character)) {
          const char int_part[2] = {character, '\0'};
          if (string_append(&token_buffer, int_part) != 0) {
            terminate(INTERNAL_ERROR, "Failed to append to token buffer");
          }
          continue;
        } else {
          terminate(ERRROR_LEXICAL, "Invalid character in integer literal");
        }

        continue;
      case STATE_DOUBLE:
        if (string_get_last(&token_buffer) == '.') {
          if (!isdigit(character)) {
            terminate(ERRROR_LEXICAL, "Invalid character in double literal");
          }
        }

        if (isalpha(character)) {
          terminate(ERRROR_LEXICAL, "Invalid character in double literal");
        }

        if (character == EOF || character == '\n' || character == ' ' ||
            character == '+' || character == '-' || character == '*' ||
            character == '/' || character == '(' || character == ')' ||
            character == ',' || character == '.' || character == ';' ||
            character == ':' || character == '=' || character == '<' ||
            character == '>' || character == '!') {
          unget_character(character);
          Token token = create_token(TOKEN_LIT_DOUBLE, current_line,
                                     current_horizontal_pos);
          token.value.fp_value = strtod(token_buffer.data, NULL);
          string_free(&token_buffer);
          return token;
        } else if (isdigit(character)) {
          const char double_part[2] = {character, '\0'};
          if (string_append(&token_buffer, double_part) != 0) {
            terminate(INTERNAL_ERROR, "Failed to append to token buffer");
          }
          continue;
        } else {
          terminate(ERRROR_LEXICAL, "Invalid character in double literal");
        }
        continue;
      case STATE_STRING:
        if (character == EOF) {
          terminate(ERRROR_LEXICAL, "Unexpected end of file in string literal");
        }

        if (character > 127) {
          terminate(ERRROR_LEXICAL, "Non-ASCII character in string literal");
        }

        if (character == '\n') {
          terminate(ERRROR_LEXICAL, "Unexpected newline in string literal");
        }

        if (character == '\\') {
          state = STATE_STRING_ESCAPE;
          continue;
        }

        if (character == '"') {
          Token token = create_token(TOKEN_LIT_STRING, current_line,
                                     current_horizontal_pos);
          token.value.str_value = token_buffer.data;
          return token;
        }

        const char string_literal_part[2] = {character, '\0'};
        if (string_append(&token_buffer, string_literal_part) != 0) {
          terminate(INTERNAL_ERROR, "Failed to append to token buffer");
        }

        continue;
      case STATE_LINE_COMMENT:
        if (character == EOF) {
          return create_token(TOKEN_EOF, current_line, current_horizontal_pos);
        }
        if (character == '\n') {
          if (eol_flag == EOL_FORBIDDEN) {
            terminate(ERRROR_LEXICAL, "Unexpected end of line");
          }

          current_line++;
          int comment_vertical_pos = 0;
          comment_vertical_pos = current_horizontal_pos;
          current_horizontal_pos = 0;
          return create_token(TOKEN_EOL, current_line - 1,
                              comment_vertical_pos);
        }
        continue;
      case STATE_SLASH:
        if (character == '/') {
          state = STATE_LINE_COMMENT;
          continue;
        } else if (character == '*') {
          state = STATE_BLOCK_COMMENT;
          block_comment_state = STATE_BLOCK_COMMENT;
          continue;
        } else if (eol_flag == EOL_REQUIRED) {
          terminate(ERRROR_LEXICAL, "Expected end of line");
        } else {
          unget_character(character);
          return create_token(TOKEN_DIVIDE, current_line, current_horizontal_pos);
        }
        continue;
      case STATE_ASSIGN:
        if (character == '=') {
          return create_token(TOKEN_EQ, current_line, current_horizontal_pos);
        } else {
          unget_character(character);
          return create_token(TOKEN_ASSIGN, current_line, current_horizontal_pos);
        }
        continue;
      case STATE_LESS:
        if (character == '=') {
          return create_token(TOKEN_LTE, current_line, current_horizontal_pos);
        } else {
          unget_character(character);
          return create_token(TOKEN_LT, current_line, current_horizontal_pos);
        }
        continue;
      case STATE_GREATER:
        if (character == '=') {
          return create_token(TOKEN_GTE, current_line, current_horizontal_pos);
        } else {
          unget_character(character);
          return create_token(TOKEN_GT, current_line, current_horizontal_pos);
        }
        continue;
      case STATE_MAIN:
        if (character == 'm') {
          int next_char = read_character();
          if (next_char == 'a') {
            next_char = read_character();
            if (next_char == 'i') {
              next_char = read_character();
              if (next_char == 'n') {
                next_char = read_character();
                if (next_char == EOF || next_char == '\n' || next_char == ' ') {
                  unget_character(next_char);
                  return create_token(TOKEN_AT_MAIN, current_line,
                                      current_horizontal_pos);
                } else {
                  terminate(ERRROR_LEXICAL,
                            "Invalid character after '@main' keyword");
                }
              }
            }
          }
        } else {
          terminate(ERRROR_LEXICAL, "Invalid character after '@'");
        }
        continue;
      case STATE_BLOCK_COMMENT:
        if (character == EOF) {
          terminate(ERRROR_LEXICAL, "Unexpected end of file in block comment");
        }
        if (character == '*') {
          state = STATE_BLOCK_COMMENT_STAR;
          block_comment_state = state;
          continue;
        }

        if (character == '\n') {
          block_comment_state = state;
          return create_eol_token(eol_flag);
        }
        continue;
      case STATE_BLOCK_COMMENT_STAR:
        if (character == EOF) {
          terminate(ERRROR_LEXICAL, "Unexpected end of file in block comment");
        }

        if (character == '/') {
          state = STATE_START;
          block_comment_state = STATE_START;
          continue;
        }

        if (character == '*') {
          state = STATE_BLOCK_COMMENT_STAR;
        } else {
          state = STATE_BLOCK_COMMENT;
        }

        block_comment_state = state;

        if (character == '\n') {
          return create_eol_token(eol_flag);
        }
        continue;
    }

    if (state != STATE_START && state != STATE_IDENTIFIER_OR_KEYWORD) {
      expecting_func_identifier = false;
    }
  }

  exit(-1);
}
