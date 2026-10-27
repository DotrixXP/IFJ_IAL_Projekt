// scanner.c
// IFJ_IAL_compiler, 9.10. 2026
// Authors: Michal Knop (xknopmi00), Dominik Pazdera (xpazded00), Matej Stanicek (xstanim00)
// Standard: C99 Lexical Analyzer for IFJ26 language.

#include "scanner.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#include "dynamic_string.h"
#include "function_list.h"
#include "stack.h"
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
static TokenType previous_token_type;
static bool previous_token_loaded = false;
static bool expecting_func_identifier = false;
static bool tab_flag = false;
static bool at_line_start = true;

static Stack *indent_stack = NULL;
static int64_t current_indent_level = 0;
static size_t pending_dedents = 0;
static size_t bracket_depth = 0;

FunctionList* scanner_get_function_list(void) { return function_list; }

void scanner_free_stack(void) {
  if (indent_stack != NULL) {
    stack_destroy(indent_stack);
    indent_stack = NULL;
  }
}

void scanner_free_function_list(void) {
  if (function_list != NULL) {
    function_list_free(function_list);
    function_list = NULL;
  }
}

void check_tab_flag(void) {
  if (tab_flag) {
    terminate(ERRROR_LEXICAL,
              "Unexpected tab character at the beginning of a line");
  }
}

static Token create_token(TokenType type, size_t line, size_t horizontal_pos) {
  Token token;
  token.type = type;
  token.line = line;
  token.horizontal_pos = horizontal_pos;
  token.value.int_value = 0;
  previous_token_type = type;
  previous_token_loaded = true;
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

static void count_leading_space(void) {
  current_indent_level++;
}

static Token create_eol_token(EOLFlag eol_flag) {
  if (eol_flag == EOL_FORBIDDEN) {
    terminate(ERRROR_LEXICAL, "Unexpected end of line");
  }

  size_t line = current_line;
  size_t horizontal_pos = current_horizontal_pos;

  current_line++;
  current_horizontal_pos = 0;
  current_indent_level = 0;
  at_line_start = true;

  return create_token(TOKEN_EOL, line, horizontal_pos);
}

Token get_next_token(EOLFlag eol_flag) {
  static ScannerState block_comment_state = STATE_START;
  ScannerState state = block_comment_state;
  DynamicString token_buffer;

  if (indent_stack == NULL) {
    indent_stack = stack_init();
    if (indent_stack == NULL) {
      terminate(INTERNAL_ERROR, "Failed to initialize indent stack");
    }
    bool success = stack_push(indent_stack, create_stack_item(0));
    if (!success) {
      terminate(INTERNAL_ERROR, "Failed to push initial indent level");
    }
  }

  if (pending_dedents > 0) {
    pending_dedents--;
    return create_token(TOKEN_DEDENT, current_line,
                        current_horizontal_pos);
  }

  while (1) {
    int character = read_character();

    switch (state) {
      case STATE_START:
        if (character == EOF) {
          StackItem top_item;
          bool success = stack_peek(indent_stack, &top_item);

          if (success) {
            int64_t top_indent_level = top_item.data;

            if (top_indent_level > 0) {
              top_indent_level--;

              if (top_indent_level > 0) {
                pending_dedents = top_indent_level;
              }

              while (indent_stack->top > 1) {
                stack_pop(indent_stack);
              }

              return create_token(TOKEN_DEDENT, current_line,
                                  current_horizontal_pos);
            }
          }
          return create_token(TOKEN_EOF, current_line, current_horizontal_pos);
        }

        if (character > 127) {
          terminate(ERRROR_LEXICAL, "Non-ASCII character");
        }

        if (character == ' ') {
          if (at_line_start) {
            count_leading_space();
          }

          continue;
        }

        if (character == '\t' &&
            at_line_start) {
          tab_flag = true;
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
          tab_flag = false;
          int comment_horizontal_pos = 0;
          comment_horizontal_pos = current_horizontal_pos;
          current_horizontal_pos = 0;
          current_indent_level = 0;
          at_line_start = true;
          return create_token(TOKEN_EOL, current_line - 1,
                              comment_horizontal_pos);
        }
        check_tab_flag();
        at_line_start = false;
        if (character == '+') {
          return create_token(TOKEN_PLUS, current_line, current_horizontal_pos);
        }
        if (character == '-') {
          return create_token(TOKEN_MINUS, current_line,
                              current_horizontal_pos);
        }
        if (character == '*') {
          return create_token(TOKEN_MULTIPLY, current_line,
                              current_horizontal_pos);
        }
        if (character == '(') {
          bracket_depth++;
          return create_token(TOKEN_LPAREN, current_line,
                              current_horizontal_pos);
        }
        if (character == ')') {
          if (bracket_depth > 0) {
            bracket_depth--;
          }
          return create_token(TOKEN_RPAREN, current_line,
                              current_horizontal_pos);
        }
        if (character == ',') {
          return create_token(TOKEN_COMMA, current_line,
                              current_horizontal_pos);
        }
        if (character == '.') {
          return create_token(TOKEN_DOT, current_line, current_horizontal_pos);
        }
        if (character == ';') {
          return create_token(TOKEN_SEMICOLON, current_line,
                              current_horizontal_pos);
        }
        if (character == ':') {
          return create_token(TOKEN_COLON, current_line,
                              current_horizontal_pos);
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
          if (bracket_depth == 0) {
            if (previous_token_loaded && previous_token_type == TOKEN_EOL) {
              StackItem top_item;
              bool success = stack_peek(indent_stack, &top_item);

              if (success) {
                int64_t top_indent_level = top_item.data;

                if (current_indent_level > top_indent_level) {
                  int64_t difference = current_indent_level - top_indent_level;
                  if (difference > 1) {
                    terminate(ERRROR_LEXICAL, "Invalid indentation level");
                  }
                  unget_character(character);
                  bool success = stack_push(indent_stack, create_stack_item(current_indent_level));
                  if (!success) {
                    terminate(INTERNAL_ERROR, "Failed to push indent level");
                  }
                  return create_token(TOKEN_INDENT, current_line,
                                      current_horizontal_pos);
                } else if (current_indent_level < top_indent_level) {
                  StackItem top_item;
                  unget_character(character);

                  while (stack_peek(indent_stack, &top_item) &&
                        top_item.data > current_indent_level) {
                    stack_pop(indent_stack);
                    pending_dedents++;
                  }

                  if (pending_dedents > 0) {
                    pending_dedents--;
                    return create_token(TOKEN_DEDENT, current_line,
                                        current_horizontal_pos);
                  }
                }
              }
            }
          } else {
            StackItem top_item;
            bool success = stack_peek(indent_stack, &top_item);

            if (success) {
              int64_t top_indent_level = top_item.data;

              if (top_indent_level > current_indent_level) {
                terminate(ERRROR_LEXICAL, "Invalid indentation level");
              }
            }
          }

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
            return create_token(TOKEN_NEQ, current_line,
                                current_horizontal_pos);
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
          state = STATE_START;
          continue;
        }

        if (character == '\n') {
          if (eol_flag == EOL_FORBIDDEN) {
            terminate(ERRROR_LEXICAL, "Unexpected end of line");
          }

          current_line++;
          int comment_horizontal_pos = 0;
          comment_horizontal_pos = current_horizontal_pos;
          current_horizontal_pos = 0;
          current_indent_level = 0;
          at_line_start = true;
          return create_token(TOKEN_EOL, current_line - 1,
                              comment_horizontal_pos);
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
          return create_token(TOKEN_DIVIDE, current_line,
                              current_horizontal_pos);
        }
        continue;
      case STATE_ASSIGN:
        if (character == '=') {
          return create_token(TOKEN_EQ, current_line, current_horizontal_pos);
        } else {
          unget_character(character);
          return create_token(TOKEN_ASSIGN, current_line,
                              current_horizontal_pos);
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
          at_line_start = false;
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