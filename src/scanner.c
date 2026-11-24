// scanner.c
// IFJ_IAL_compiler, 9.10. 2026
// Authors: Michal Knop (xknopmi00), Dominik Pazdera (xpazded00), Matej Stanicek
// (xstanim00) Standard: C99 Lexical Analyzer for IFJ26 language.

#include "scanner.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dynamic_string.h"
#include "error_handler.h"
#include "function_list.h"
#include "stack.h"
#include "utils.h"

typedef enum {
  STATE_START,
  STATE_IDENTIFIER_OR_KEYWORD,
  STATE_INT,
  STATE_DOT,
  STATE_INT_UNDERSCORE,
  STATE_INT_ZERO,
  STATE_DOUBLE,
  STATE_DOUBLE_EXPONENT_LETTER,
  STATE_DOUBLE_EXPONENT,
  STATE_DOUBLE_EXPONENT_SIGN,
  STATE_DOUBLE_DOT,
  STATE_DOUBLE_UNDERSCORE,
  STATE_DOUBLE_EXPONENT_UNDERSCORE,
  STATE_STRING,
  STATE_MULTILINE_STRING,
  STATE_LINE_COMMENT,
  STATE_BLOCK_COMMENT,
  STATE_SLASH,
  STATE_ASSIGN,
  STATE_MAIN,
  STATE_LESS,
  STATE_GREATER,
  STATE_STRING_ESCAPE,
  STATE_AFTER_MULTILINE_COMMENT,

} ScannerState;

static size_t current_line = 1;
static size_t current_horizontal_pos = 0;

static FunctionList* function_list = NULL;
static bool expecting_func_identifier = false;

static bool tab_flag = false;
static bool at_line_start = true;
static bool line_layout_processed =
    false;  // turned off at the start due to a inconsistent sending of INDENT
            // token before import
static bool first_token_seen = false;  // skips first line indentation check
static bool line_starts_with_closing_bracket = false;

static Stack* indent_stack = NULL;
static Stack* bracket_indent_stack = NULL;
static int64_t current_indent_level = 0;
static int64_t logical_line_indent = 0;
static size_t pending_dedents = 0;
static size_t pending_indents = 0;
static size_t parenthesis_depth = 0;
static bool trailing_comma = false;
static size_t trailing_comma_line = 0;
static size_t block_comment_depth = 0;
static bool block_comment_has_newline = false;
static bool suppress_empty_eol = true;

FunctionList* scanner_get_function_list(void) { return function_list; }

void scanner_free_stack(void) {
  if (indent_stack != NULL) {
    stack_destroy(indent_stack);
    indent_stack = NULL;
  }
  if (bracket_indent_stack != NULL) {
    stack_destroy(bracket_indent_stack);
    bracket_indent_stack = NULL;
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
    error_exit(ERR_LEX, "Unexpected tab character at the beginning of a line");
  }
}

void reset_flags(void) {
  tab_flag = false;
  at_line_start = true;
  line_starts_with_closing_bracket = false;
  line_layout_processed = false;
}

static Token create_token(TokenType type, size_t line, size_t horizontal_pos) {
  Token token;
  token.type = type;
  token.line = line;
  token.horizontal_pos = horizontal_pos;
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

static void count_leading_space(void) { current_indent_level++; }

static void process_line_indentation(void) {
  StackItem top_item;

  if (!stack_peek(indent_stack, &top_item)) {
    error_exit(ERR_COMPILER_INTERNAL, "Failed to inspect indentation stack");
  }

  int64_t top_indent_level = top_item.type.int_value;

  if (parenthesis_depth > 0) {
    if (line_starts_with_closing_bracket) {
      StackItem bracket_base;
      if (!stack_peek(bracket_indent_stack, &bracket_base)) {
        error_exit(ERR_COMPILER_INTERNAL,
                   "Failed to inspect bracket indentation stack");
      }
      if (current_indent_level != bracket_base.type.int_value) {
        error_exit(ERR_LEX, "Invalid indentation level inside brackets");
      }
    } else if (current_indent_level <= logical_line_indent) {
      error_exit(ERR_LEX, "Invalid indentation level inside brackets");
    }

    return;
  }

  if (current_indent_level > top_indent_level) {
    StackItem* item = create_int_stack_item(current_indent_level);
    if (item == NULL || !stack_push(indent_stack, item)) {
      destroy_stack_item(item);
      error_exit(ERR_COMPILER_INTERNAL, "Failed to push indent level");
    }

    pending_indents++;
    return;
  }

  if (current_indent_level < top_indent_level) {
    while (stack_peek(indent_stack, &top_item) &&
           top_item.type.int_value > current_indent_level) {
      stack_pop(indent_stack);
      pending_dedents++;
    }

    if (!stack_peek(indent_stack, &top_item) ||
        top_item.type.int_value != current_indent_level) {
      error_exit(ERR_LEX, "Invalid indentation level");
    }
  }
}

static Token assemble_double_token(DynamicString* token_buffer) {
  Token token =
      create_token(TOKEN_LIT_DOUBLE, current_line, current_horizontal_pos);
  errno = 0;
  token.value.fp_value = strtod(token_buffer->data, NULL);

  if (errno == ERANGE || !isfinite(token.value.fp_value)) {
    string_free(token_buffer);
    error_exit(ERR_LEX, "Double literal out of range!");
  }
  string_free(token_buffer);
  return token;
}

Token get_next_token(void) {
  ScannerState state = STATE_START;
  DynamicString token_buffer;

  if (indent_stack == NULL) {
    indent_stack = stack_init();
    if (indent_stack == NULL) {
      error_exit(ERR_COMPILER_INTERNAL, "Failed to initialize indent stack");
    }
    bool success = stack_push(indent_stack, create_int_stack_item(0));
    if (!success) {
      error_exit(ERR_COMPILER_INTERNAL, "Failed to push initial indent level");
    }
  }

  if (pending_dedents > 0) {
    pending_dedents--;
    return create_token(TOKEN_DEDENT, current_line, current_horizontal_pos);
  }

  int quote_count = 0;
  while (1) {
    int character = read_character();

    switch (state) {
      case STATE_START:
        if (character == EOF) {
          if (parenthesis_depth == 0 && !suppress_empty_eol) {
            suppress_empty_eol = true;
            return create_token(TOKEN_EOL, current_line,
                                current_horizontal_pos);
          }

          StackItem top_item;
          bool success = stack_peek(indent_stack, &top_item);

          if (success) {
            if (indent_stack->top > 1) {
              stack_pop(indent_stack);
              return create_token(TOKEN_DEDENT, current_line,
                                  current_horizontal_pos);
            }
          }
          return create_token(TOKEN_EOF, current_line, current_horizontal_pos);
        }

        if (character > 127) {
          error_exit(ERR_LEX, "Non-ASCII character");
        }

        if (character == ' ') {
          if (at_line_start) {
            count_leading_space();
          }

          continue;
        }

        if (character == '\t' && at_line_start) {
          tab_flag = true;
          continue;
        } else if (character == '\t') {
          continue;
        }

        // Specific tokens
        if (character == '\n') {
          current_line++;
          int comment_horizontal_pos = 0;
          comment_horizontal_pos = current_horizontal_pos;
          current_horizontal_pos = 0;
          current_indent_level = 0;
          reset_flags();

          if (parenthesis_depth > 0) {
            state = STATE_START;
            block_comment_has_newline = false;
            continue;
          }

          if (suppress_empty_eol) {
            continue;
          }

          suppress_empty_eol = true;
          return create_token(TOKEN_EOL, current_line - 1,
                              comment_horizontal_pos);
        }

        if (character == ')' && at_line_start) {
          line_starts_with_closing_bracket = true;
        }

        check_tab_flag();
        at_line_start = false;
        if (character != '/') {
          suppress_empty_eol = false;
        }

        if (!line_layout_processed && character != '/') {
          line_layout_processed = true;
          if (!first_token_seen) {  // indentation of prolog line is ignored
            first_token_seen = true;
          } else {
            process_line_indentation();
          }

          if (pending_indents > 0 || pending_dedents > 0) {
            unget_character(character);

            if (pending_indents > 0) {
              pending_indents--;
              return create_token(TOKEN_INDENT, current_line,
                                  current_horizontal_pos);
            }

            pending_dedents--;
            return create_token(TOKEN_DEDENT, current_line,
                                current_horizontal_pos);
          }
        }

        if (character == '+') {
          trailing_comma = false;
          return create_token(TOKEN_PLUS, current_line, current_horizontal_pos);
        }
        if (character == '-') {
          trailing_comma = false;
          return create_token(TOKEN_MINUS, current_line,
                              current_horizontal_pos);
        }
        if (character == '*') {
          trailing_comma = false;
          return create_token(TOKEN_MULTIPLY, current_line,
                              current_horizontal_pos);
        }
        if (character == '(') {
          trailing_comma = false;
          if (bracket_indent_stack == NULL) {
            bracket_indent_stack = stack_init();
            if (bracket_indent_stack == NULL) {
              error_exit(ERR_COMPILER_INTERNAL,
                         "Failed to initialize bracket indentation stack");
            }
          }

          StackItem* item = create_int_stack_item(current_indent_level);
          if (item == NULL || !stack_push(bracket_indent_stack, item)) {
            destroy_stack_item(item);
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to push bracket indentation level");
          }
          if (parenthesis_depth == 0) {
            logical_line_indent = current_indent_level;
          }
          parenthesis_depth++;
          return create_token(TOKEN_LPAREN, current_line,

                              current_horizontal_pos);
        }
        if (character == ')') {
          if (trailing_comma && trailing_comma_line == current_line) {
            error_exit(ERR_SYNTAX,
                       "Trailing comma must be followed by a newline");
          }
          trailing_comma = false;
          if (parenthesis_depth > 0) {
            parenthesis_depth--;
            stack_pop(bracket_indent_stack);  // Removed impossible crash check
                                              // for stack_pop
          }
          return create_token(TOKEN_RPAREN, current_line,

                              current_horizontal_pos);
        }
        if (character == ',') {
          trailing_comma = true;
          trailing_comma_line = current_line;
          return create_token(TOKEN_COMMA, current_line,
                              current_horizontal_pos);
        }
        if (character == '.') {
          trailing_comma = false;
          state = STATE_DOT;
          continue;
        }
        if (character == ';') {
          trailing_comma = false;
          return create_token(TOKEN_SEMICOLON, current_line,
                              current_horizontal_pos);
        }
        if (character == ':') {
          trailing_comma = false;
          return create_token(TOKEN_COLON, current_line,
                              current_horizontal_pos);
        }
        if (character == '/') {
          state = STATE_SLASH;
          continue;
        }

        if (character == '=') {
          trailing_comma = false;
          state = STATE_ASSIGN;
          continue;
        }

        if (character == '0') {
          trailing_comma = false;
          if (string_new(&token_buffer, 16) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to allocate memory for token buffer");
          }
          if (string_append(&token_buffer, "0") != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          state = STATE_INT_ZERO;
          continue;
        }
        if (isdigit(character) && character != '0') {
          trailing_comma = false;
          if (string_new(&token_buffer, 16) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to allocate memory for token buffer");
          }
          if (string_append(&token_buffer, (char[]){character, '\0'}) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          state = STATE_INT;
          continue;
        }

        if (isalpha(character) || character == '_') {
          trailing_comma = false;
          if (string_new(&token_buffer, 16) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to allocate memory for token buffer");
          }

          const char first_char[2] = {character, '\0'};
          if (string_append(&token_buffer, first_char) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }

          state = STATE_IDENTIFIER_OR_KEYWORD;
          continue;
        }

        if (character == '"') {
          trailing_comma = false;
          if (string_new(&token_buffer, 16) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to allocate memory for token buffer");
          }
          state = STATE_STRING;
          continue;
        }

        if (character == '<') {
          trailing_comma = false;
          state = STATE_LESS;
          continue;
        }

        if (character == '>') {
          trailing_comma = false;
          state = STATE_GREATER;
          continue;
        }

        if (character == '@') {
          trailing_comma = false;
          state = STATE_MAIN;
          continue;
        }

        if (character == '!') {
          trailing_comma = false;
          char next_character = read_character();
          if (next_character == '=') {
            return create_token(TOKEN_NEQ, current_line,
                                current_horizontal_pos);
          } else {
            error_exit(ERR_LEX, "Invalid character after '!'");
          }
          continue;
        }

        error_exit(ERR_LEX, "Invalid character");
        break;
      case STATE_DOT:
        if (isdigit(character)) {
          if (string_new(&token_buffer, 16) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to allocate memory for token buffer");
          }
          if (string_append(&token_buffer, ".") != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          const char double_part[2] = {character, '\0'};
          if (string_append(&token_buffer, double_part) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          state = STATE_DOUBLE;
          continue;
        } else {
          unget_character(character);
          return create_token(TOKEN_DOT, current_line, current_horizontal_pos);
        }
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
            error_exit(ERR_LEX, "Invalid escape sequence");
            continue;
        }

        const char escape_sequence[2] = {escape_char, '\0'};
        if (string_append(&token_buffer, escape_sequence) != 0) {
          error_exit(ERR_COMPILER_INTERNAL, "Failed to append to token buffer");
        }
        state = STATE_STRING;
        continue;
      }
      case STATE_IDENTIFIER_OR_KEYWORD:
        if (isalnum(character) || character == '_') {
          const char identifier_part[2] = {character, '\0'};
          if (string_append(&token_buffer, identifier_part) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          continue;
        }
        unget_character(character);
        if (strcmp(token_buffer.data, "_") == 0) {
          string_free(&token_buffer);
          error_exit(ERR_LEX,
                     "Invalid identifier: '_' is not allowed as an identifier");
        }
        TokenType type = keyword_token(token_buffer.data);
        Token token = create_token(type, current_line, current_horizontal_pos);

        if (type == TOKEN_IDENTIFIER) {
          token.value.str_value = token_buffer.data;

          if (expecting_func_identifier) {
            if (function_list == NULL) {
              function_list = function_list_init();
              if (function_list == NULL) {
                error_exit(ERR_COMPILER_INTERNAL,
                           "Failed to initialize function list");
              }
            }

            if (function_list_add(function_list, token_buffer) !=
                EXIT_SUCCESS) {
              error_exit(ERR_COMPILER_INTERNAL,
                         "Failed to add function name to list");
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
        if (character == '.') {
          state = STATE_DOUBLE_DOT;
          if (string_append(&token_buffer, ".") != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          continue;
        } else if (character == 'e' || character == 'E') {
          state = STATE_DOUBLE_EXPONENT_LETTER;
          if (string_append(&token_buffer, "e") != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          continue;
        } else if (isdigit(character)) {
          const char int_part[2] = {character, '\0'};
          if (string_append(&token_buffer, int_part) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          continue;

        } else if (character == 'd' || character == 'D') {
          return assemble_double_token(&token_buffer);
        } else if (character == '_') {
          state = STATE_INT_UNDERSCORE;
          continue;
        } else {
          unget_character(character);
          Token token =
              create_token(TOKEN_LIT_INT, current_line, current_horizontal_pos);

          errno = 0;
          token.value.int_value = strtoll(token_buffer.data, NULL, 10);

          if (errno == ERANGE) {
            string_free(&token_buffer);
            error_exit(ERR_LEX, "Integer literal out of range");
          }

          string_free(&token_buffer);
          return token;
        }
        continue;
      case STATE_INT_UNDERSCORE:
        if (isdigit(character)) {
          state = STATE_INT;
          const char int_part[2] = {character, '\0'};
          if (string_append(&token_buffer, int_part) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          continue;

        } else if (character == '_') {
          continue;
        } else {
          error_exit(ERR_LEX,
                     "Invalid character in integer literal after underscore");
        }
      case STATE_DOUBLE_UNDERSCORE:
        if (isdigit(character)) {
          state = STATE_DOUBLE;
          const char int_part[2] = {character, '\0'};
          if (string_append(&token_buffer, int_part) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          continue;

        } else if (character == '_') {
          continue;
        } else {
          error_exit(ERR_LEX,
                     "Invalid character in integer literal after underscore");
        }
      case STATE_DOUBLE_EXPONENT_UNDERSCORE:
        if (isdigit(character)) {
          state = STATE_DOUBLE_EXPONENT;
          const char int_part[2] = {character, '\0'};
          if (string_append(&token_buffer, int_part) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          continue;

        } else if (character == '_') {
          continue;
        } else {
          error_exit(ERR_LEX,
                     "Invalid character in integer literal after underscore");
        }
      case STATE_INT_ZERO:
        if (character == '.') {
          state = STATE_DOUBLE_DOT;
          if (string_append(&token_buffer, ".") != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
        } else if (isdigit(character) || character == '_') {
          string_free(&token_buffer);
          error_exit(ERR_LEX, "Invalid number after leading zero");
        } else if (character == 'e' || character == 'E') {
          state = STATE_DOUBLE_EXPONENT_LETTER;
          if (string_append(&token_buffer, "e") != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
        } else if (character == 'd' || character == 'D') {
          return assemble_double_token(&token_buffer);
        } else {
          unget_character(character);
          Token token =
              create_token(TOKEN_LIT_INT, current_line, current_horizontal_pos);
          token.value.int_value = 0;
          string_free(&token_buffer);
          return token;
        }
        continue;
      case STATE_DOUBLE:
        if (character == 'e' || character == 'E') {
          state = STATE_DOUBLE_EXPONENT_LETTER;
          if (string_append(&token_buffer, "e") != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          continue;
        } else if (character == 'd' || character == 'D') {
          return assemble_double_token(&token_buffer);
        } else if (isdigit(character)) {
          const char double_part[2] = {character, '\0'};
          if (string_append(&token_buffer, double_part) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          continue;
        } else if (character == '_') {
          state = STATE_DOUBLE_UNDERSCORE;
          continue;
        } else {
          unget_character(character);
          return assemble_double_token(&token_buffer);
        }
      case STATE_DOUBLE_DOT:
        if (isdigit(character)) {
          state = STATE_DOUBLE;
          const char double_part[2] = {character, '\0'};
          if (string_append(&token_buffer, double_part) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          continue;
        } else {
          error_exit(ERR_LEX, "Invalid character in double literal after dot");
        }
        continue;
      case STATE_DOUBLE_EXPONENT_LETTER:
        if (isdigit(character)) {
          state = STATE_DOUBLE_EXPONENT;
          const char double_part[2] = {character, '\0'};
          if (string_append(&token_buffer, double_part) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          continue;
        } else if (character == '+' || character == '-') {
          state = STATE_DOUBLE_EXPONENT_SIGN;
          const char double_part[2] = {character, '\0'};
          if (string_append(&token_buffer, double_part) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          continue;
        } else {
          error_exit(ERR_LEX, "Invalid character in double literal exponent");
        }
        continue;
      case STATE_DOUBLE_EXPONENT_SIGN:
        if (isdigit(character)) {
          state = STATE_DOUBLE_EXPONENT;
          const char double_part[2] = {character, '\0'};
          if (string_append(&token_buffer, double_part) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          continue;
        } else {
          error_exit(ERR_LEX, "Invalid character in double literal exponent");
        }
      case STATE_DOUBLE_EXPONENT:
        if (isdigit(character)) {
          const char double_part[2] = {character, '\0'};
          if (string_append(&token_buffer, double_part) != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          continue;
        } else if (character == '_') {
          state = STATE_DOUBLE_EXPONENT_UNDERSCORE;
          continue;
        } else if (character == 'd' || character == 'D') {
          return assemble_double_token(&token_buffer);
        } else {
          unget_character(character);
          return assemble_double_token(&token_buffer);
        }
      case STATE_STRING:
        if (character == EOF) {
          error_exit(ERR_LEX, "Unexpected end of file in string literal");
        }

        if (character > 127) {
          error_exit(ERR_LEX, "Non-ASCII character in string literal");
        }

        if (character == '\n') {
          error_exit(ERR_LEX, "Unexpected newline in string literal");
        }

        if (character == '\\') {
          state = STATE_STRING_ESCAPE;
          continue;
        }

        if (character == '"') {
          if (token_buffer.length == 0) {
            int next_char = read_character();
            if (next_char == '"') {
              state = STATE_MULTILINE_STRING;
              quote_count = 0;
              continue;
            }
            unget_character(next_char);
          }
          Token token = create_token(TOKEN_LIT_STRING, current_line,
                                     current_horizontal_pos);
          token.value.str_value = token_buffer.data;
          return token;
        }

        const char string_literal_part[2] = {character, '\0'};
        if (string_append(&token_buffer, string_literal_part) != 0) {
          error_exit(ERR_COMPILER_INTERNAL, "Failed to append to token buffer");
        }

        continue;
      case STATE_MULTILINE_STRING:
        if (character == EOF) {
          error_exit(ERR_LEX, "Unexpected end of file in string literal");
        }

        if (character > 127) {
          error_exit(ERR_LEX, "Non-ASCII character in string literal");
        }

        if (character == '"') {
          quote_count++;
          if (quote_count == 3) {
            Token token = create_token(TOKEN_LIT_STRING, current_line,
                                       current_horizontal_pos);
            token.value.str_value = token_buffer.data;
            return token;
          }
          continue;
        }

        while (quote_count > 0) {
          if (string_append(&token_buffer, "\"") != 0) {
            error_exit(ERR_COMPILER_INTERNAL,
                       "Failed to append to token buffer");
          }
          quote_count--;
        }
        if (character == '\n') {
          current_line++;
          current_horizontal_pos = 0;
        }
        const char ml_part[2] = {character, '\0'};
        if (string_append(&token_buffer, ml_part) != 0) {
          error_exit(ERR_COMPILER_INTERNAL, "Failed to append to token buffer");
        }
        continue;
      case STATE_LINE_COMMENT:
        if (character == EOF) {
          block_comment_has_newline = false;
          state = STATE_START;
          continue;
        }

        if (character == '\n') {
          current_line++;
          int comment_horizontal_pos = current_horizontal_pos;
          current_horizontal_pos = 0;
          current_indent_level = 0;
          reset_flags();
          block_comment_has_newline = false;
          state = STATE_START;
          if (parenthesis_depth > 0 || suppress_empty_eol) {
            continue;
          }
          suppress_empty_eol = true;
          return create_token(TOKEN_EOL, current_line - 1,
                              comment_horizontal_pos);
        }
        continue;
      case STATE_SLASH:
        if (character == '/') {
          state = STATE_LINE_COMMENT;
          continue;
        } else if (character == '*') {
          block_comment_depth++;
          state = STATE_BLOCK_COMMENT;
          continue;
        } else {
          trailing_comma = false;
          if (block_comment_has_newline) {
            error_exit(ERR_SYNTAX, "Unexpected token after multiline comment");
          }
          suppress_empty_eol = false;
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
                if (next_char == EOF || next_char == '\n' || next_char == ' ' ||
                    next_char == '\t') {
                  unget_character(next_char);
                  return create_token(TOKEN_AT_MAIN, current_line,
                                      current_horizontal_pos);
                } else {
                  error_exit(ERR_LEX,
                             "Invalid character after '@main' keyword");
                }
              }
            }
          }
        }
        error_exit(ERR_LEX, "Invalid character after '@'");
      case STATE_BLOCK_COMMENT:
        if (character == EOF) {
          error_exit(ERR_LEX, "Unexpected end of file in block comment");
        }

        if (character == '*') {
          int next_character = read_character();

          if (next_character == '/') {
            block_comment_depth--;

            if (block_comment_depth == 0) {
              state = block_comment_has_newline ? STATE_AFTER_MULTILINE_COMMENT
                                                : STATE_START;
            }
          } else {
            unget_character(next_character);
          }

          continue;
        }

        if (character == '/') {
          int next_character = read_character();
          if (next_character == '*') {
            block_comment_depth++;
          } else {
            unget_character(next_character);
          }
        }

        if (character == '\n') {
          current_line++;
          current_horizontal_pos = 0;
          block_comment_has_newline = true;
        }

        continue;
      case STATE_AFTER_MULTILINE_COMMENT:
        if (character == ' ' || character == '\t') {
          continue;
        }

        if (character == '\n') {
          Token token =
              create_token(TOKEN_EOL, current_line, current_horizontal_pos);

          current_line++;
          current_horizontal_pos = 0;
          current_indent_level = 0;
          reset_flags();
          block_comment_has_newline = false;
          state = STATE_START;
          if (parenthesis_depth > 0 || suppress_empty_eol) {
            continue;
          }
          suppress_empty_eol = true;
          return token;
        }

        if (character == EOF) {
          block_comment_has_newline = false;
          state = STATE_START;
          continue;
        }

        if (character == '/') {
          state = STATE_SLASH;
          at_line_start = false;
          continue;
        }
        error_exit(ERR_SYNTAX, "Unexpected token after multiline comment");
    }
  }

  exit(-1);
}
