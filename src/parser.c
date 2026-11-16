// parser.c
// IFJ_IAL_compiler, 10. 11. 2026
// Authors: Michal Knop (xknopmi00)
// Standard: C99
// Implementation of parser LL table

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "ast.h"
#include "error_handler.h"
#include "parser_private.h"
#include "scanner.h"
#include "types.h"

static AstNode* parse_prog(Parser* parser);
static void parse_top_func_list(Parser* parser, AstList* func_list);
static bool parse_main_opt(Parser* parser);
static void parse_eol_opt(Parser* parser);
static AstNode* parse_func_def(Parser* parser, bool is_main);
static AstNode* parse_func_body(Parser* parser);
static void parse_params(Parser* parser, AstList* params);
static AstNode* parse_param(Parser* parser);
static DataType parse_type(Parser* parser);
static void parse_param_list(Parser* parser, AstList* params);
static DataType parse_type_opt(Parser* parser);
static void parse_args(Parser* parser, AstList* args);
static void parse_arg_list(Parser* parser, AstList* args);
static AstNode* parse_block(Parser* parser);
static void parse_statement(Parser* parser);
static void parse_statement_list(Parser* parser);
static void parse_simple_stmt(Parser* parser);
static void parse_line_end(Parser* parser);
static void parse_var_def(Parser* parser);
static void parse_mutability(Parser* parser);
static void parse_assignment(Parser* parser);
static void parse_return(Parser* parser);
static void parse_expr_opt(Parser* parser);
static void parse_if(Parser* parser);
static void parse_while(Parser* parser);

const char* token_type_to_str(TokenType type) {
  // No default branch: -Wswitch then reports any TokenType missing here.
  switch (type) {
    case TOKEN_EOF:
      return "end of file";
    case TOKEN_EOL:
      return "end of line";
    case TOKEN_INDENT:
      return "indent";
    case TOKEN_DEDENT:
      return "dedent";
    case TOKEN_ERROR:
      return "error token";
    case TOKEN_LIT_INT:
      return "Int literal";
    case TOKEN_LIT_DOUBLE:
      return "Double literal";
    case TOKEN_LIT_STRING:
      return "String literal";
    case TOKEN_IDENTIFIER:
      return "identifier";
    case TOKEN_AT_MAIN:
      return "'@main'";
    case TOKEN_KW_DEF:
      return "'def'";
    case TOKEN_KW_VAL:
      return "'val'";
    case TOKEN_KW_VAR:
      return "'var'";
    case TOKEN_KW_IF:
      return "'if'";
    case TOKEN_KW_THEN:
      return "'then'";
    case TOKEN_KW_ELSE:
      return "'else'";
    case TOKEN_KW_WHILE:
      return "'while'";
    case TOKEN_KW_DO:
      return "'do'";
    case TOKEN_KW_RETURN:
      return "'return'";
    case TOKEN_KW_IMPORT:
      return "'import'";
    case TOKEN_KW_INT:
      return "'Int'";
    case TOKEN_KW_DOUBLE:
      return "'Double'";
    case TOKEN_KW_STRING:
      return "'String'";
    case TOKEN_KW_UNIT:
      return "'Unit'";
    case TOKEN_KW_BOOLEAN:
      return "'Boolean'";
    case TOKEN_ASSIGN:
      return "'='";
    case TOKEN_PLUS:
      return "'+'";
    case TOKEN_MINUS:
      return "'-'";
    case TOKEN_MULTIPLY:
      return "'*'";
    case TOKEN_DIVIDE:
      return "'/'";
    case TOKEN_EQ:
      return "'=='";
    case TOKEN_NEQ:
      return "'!='";
    case TOKEN_LT:
      return "'<'";
    case TOKEN_LTE:
      return "'<='";
    case TOKEN_GT:
      return "'>'";
    case TOKEN_GTE:
      return "'>='";
    case TOKEN_LPAREN:
      return "'('";
    case TOKEN_RPAREN:
      return "')'";
    case TOKEN_COLON:
      return "':'";
    case TOKEN_COMMA:
      return "','";
    case TOKEN_SEMICOLON:
      return "';'";
    case TOKEN_DOT:
      return "'.'";
  }
  return "unknown token";  // value outside the enum
}

#if defined(__GNUC__) || defined(__clang__)
__attribute__((noreturn))
#endif
static void
syntax_error(Parser* parser, const char* expected) {
  char buff[128];
  snprintf(buff, sizeof(buff), "%lu:%lu: Expected %s, got %s ",
           (unsigned long)parser->current.line,
           (unsigned long)parser->current.horizontal_pos, expected,
           token_type_to_str(parser->current.type));
  if (parser->current.type == TOKEN_IDENTIFIER) {
    strcat(buff, parser->current.value.str_value);
  }
  error_exit(ERR_SYNTAX, buff);
}

void token_free(Token* token) {
  if (token == NULL) {
    return;
  }
  if (token->type == TOKEN_IDENTIFIER || token->type == TOKEN_LIT_STRING) {
    free(token->value.str_value);
    token->value.str_value = NULL;
  }
}

Token token_save(Parser* parser) {
  Token token = parser->current;
  parser->current.value.str_value = NULL;
  return token;
}

void parser_next(Parser* parser) {
  token_free(&parser->current);
  if (parser->next_valid) {
    parser->current = parser->next;
  } else {
    parser->current = get_next_token();
  }
  parser->next_valid = false;
}

Token parser_peek(Parser* parser) {
  if (!parser->next_valid) {
    parser->next = get_next_token();
    parser->next_valid = true;
  }
  return parser->next;
}

void parser_expect(Parser* parser, TokenType type) {
  parser_check(parser, type);
  parser_next(parser);
}

void parser_check(Parser* parser, TokenType type) {
  if (parser->current.type != type) {
    syntax_error(parser, token_type_to_str(type));
  }
}

static void parse_arg_list(Parser* parser, AstList* args) {
  switch (parser->current.type) {
    case TOKEN_RPAREN:
      return;
    case TOKEN_COMMA:
      parser_next(parser);
      parse_args(parser, args);
      break;
    default:
      syntax_error(parser, "',' or ')'");
  }
}

static void parse_args(Parser* parser, AstList* args) {
  switch (parser->current.type) {
    case TOKEN_IDENTIFIER:
    case TOKEN_LPAREN:
    case TOKEN_LIT_INT:
    case TOKEN_LIT_DOUBLE:
    case TOKEN_LIT_STRING:
    case TOKEN_MINUS: {
      AstNode* arg = parse_expr(parser);
      if (!ast_list_append(parser->ast, args, arg)) {
        error_exit(ERR_COMPILER_INTERNAL, "Failed to append a node.");
      }
      parse_arg_list(parser, args);
    } break;
    case TOKEN_RPAREN:
      return;
    default:
      syntax_error(parser, "identifier or '(' or ')' or literal or '-'");
  }
}

AstNode* parse_func_call(Parser* parser) {
  parser_check(parser, TOKEN_IDENTIFIER);
  Token id = token_save(parser);
  parser_next(parser);
  parser_expect(parser, TOKEN_LPAREN);
  AstList args = {0};
  parse_args(parser, &args);
  parser_expect(parser, TOKEN_RPAREN);

  AstNode* node = ast_create_call(parser->ast, &id, &args);
  if (node == NULL) {
    error_exit(ERR_COMPILER_INTERNAL, "Failed to create a call node.");
  }
  token_free(&id);
  return node;
}

static AstNode* parse_prog(Parser* parser) {
  switch (parser->current.type) {
    case TOKEN_KW_IMPORT:
    case TOKEN_EOL:
      parse_eol_opt(parser);
      parser_expect(parser, TOKEN_KW_IMPORT);
      parser_check(parser, TOKEN_IDENTIFIER);
      if (strcmp(parser->current.value.str_value, "ifj26") != 0) {
        syntax_error(parser, "identifier ifj26");
      }
      parser_next(parser);
      parser_expect(parser, TOKEN_DOT);
      parser_expect(parser, TOKEN_MULTIPLY);
      parser_expect(parser, TOKEN_EOL);
      AstList func_list = {0};
      parse_top_func_list(parser, &func_list);
      parser_expect(parser, TOKEN_EOF);
      AstNode* prog = ast_create_program(parser->ast, &func_list);
      if (prog == NULL) {
        error_exit(ERR_COMPILER_INTERNAL, "Failed to create program node.");
      }
      return prog;
    default:
      syntax_error(parser, "keyword 'import' or end of line");
  }
}

static void parse_top_func_list(Parser* parser, AstList* func_list) {
  switch (parser->current.type) {
    case TOKEN_AT_MAIN:
    case TOKEN_KW_DEF: {
      bool is_main = parse_main_opt(parser);
      AstNode* func = parse_func_def(parser, is_main);
      if (!ast_list_append(parser->ast, func_list, func)) {
        error_exit(ERR_COMPILER_INTERNAL, "Failed to append a node.");
      }
      parse_top_func_list(parser, func_list);
      return;
    }
    case TOKEN_EOF:
      return;
    default:
      syntax_error(parser, "'@main' or 'def' or end of file");
  }
}

static bool parse_main_opt(Parser* parser) {
  switch (parser->current.type) {
    case TOKEN_AT_MAIN:
      parser_expect(parser, TOKEN_AT_MAIN);
      parse_eol_opt(parser);
      return true;

    case TOKEN_KW_DEF:
      return false;

    default:
      syntax_error(parser, "'@main' or 'def'");
  }
}

static void parse_eol_opt(Parser* parser) {
  switch (parser->current.type) {
    case TOKEN_EOL:
      parser_expect(parser, TOKEN_EOL);
      return;
    case TOKEN_KW_IMPORT:
    case TOKEN_KW_DEF:
    case TOKEN_IDENTIFIER:
    case TOKEN_LPAREN:
    case TOKEN_DEDENT:
    case TOKEN_KW_VAR:
    case TOKEN_KW_VAL:
    case TOKEN_KW_RETURN:
    case TOKEN_KW_IF:
    case TOKEN_KW_WHILE:
    case TOKEN_LIT_INT:
    case TOKEN_LIT_DOUBLE:
    case TOKEN_LIT_STRING:
    case TOKEN_MINUS:
      return;
    default:
      syntax_error(parser,
                   "'import' or 'def or identifier or '(' or dedent or 'var' "
                   "or 'val' or 'return' or 'if' or 'while' or Int literal or "
                   "Double literal or String literal or '-' or end of line");
  }
}

static AstNode* parse_func_def(Parser* parser, bool is_main) {
  if (parser->current.type == TOKEN_KW_DEF) {
    parser_expect(parser, TOKEN_KW_DEF);
    parser_check(parser, TOKEN_IDENTIFIER);
    Token id = token_save(parser);
    parser_next(parser);
    parser_expect(parser, TOKEN_LPAREN);
    AstList params = {0};
    parse_params(parser, &params);
    parser_expect(parser, TOKEN_RPAREN);
    DataType type = parse_type_opt(parser);
    parser_expect(parser, TOKEN_ASSIGN);
    AstNode* body = parse_func_body(parser);
    AstNode* func_node =
        ast_create_func_def(parser->ast, &id, type, &params, body, is_main);
    if (func_node == NULL) {
      error_exit(ERR_COMPILER_INTERNAL,
                 "Failed to create a function definition node.");
    }
    token_free(&id);
    return func_node;
  }
  syntax_error(parser, "'def'");
}

static AstNode* parse_func_body(Parser* parser) {
  switch (parser->current.type) {
    case TOKEN_IDENTIFIER:
    case TOKEN_LPAREN:
    case TOKEN_LIT_INT:
    case TOKEN_LIT_DOUBLE:
    case TOKEN_LIT_STRING:
    case TOKEN_MINUS: {
      AstNode* expr = parse_expr(parser);
      parser_expect(parser, TOKEN_EOL);
      return expr;
    }

    case TOKEN_EOL:
      parser_expect(parser, TOKEN_EOL);
      return parse_block(parser);

    default:
      syntax_error(parser,
                   "end of line or identifier or '(' or Int literal or "
                   "Double literal or String literal or '-'");
  }
}

static void parse_params(Parser* parser, AstList* params) {
  switch (parser->current.type) {
    case TOKEN_IDENTIFIER: {
      AstNode* param = parse_param(parser);
      if (!ast_list_append(parser->ast, params, param)) {
        error_exit(ERR_COMPILER_INTERNAL, "Fialed to append a param node.");
      }
      parse_param_list(parser, params);
    }
    case TOKEN_RPAREN:
      return;
    default:
      syntax_error(parser, "identifier or ')'");
  }
}

static AstNode* parse_param(Parser* parser) {
  if (parser->current.type == TOKEN_IDENTIFIER) {
    parser_check(parser, TOKEN_IDENTIFIER);
    Token id = token_save(parser);
    parser_next(parser);
    parser_expect(parser, TOKEN_COLON);
    DataType type = parse_type(parser);
    AstNode* param = ast_create_param(parser->ast, &id, type);
    if (param == NULL) {
      error_exit(ERR_COMPILER_INTERNAL, "Failed to create a param node.");
    }
    token_free(&id);
    return param;
  }
  syntax_error(parser, "identifier");
}
