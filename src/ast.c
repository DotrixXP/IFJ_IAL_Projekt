// ast.c
// IFJ_IAL_compiler, 18. 10. 2026
// Authors: Michal Knop (xknopmi00)
// Standard: C99
// Implementation of abstract syntax tree

#include "ast.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "arena.h"
#include "types.h"

bool ast_init(Ast* ast, size_t size) {
  ast->arena = arena_init(size);
  ast->root = NULL;

  return ast->arena != NULL;
}

void ast_reset(Ast* ast) {
  arena_reset(ast->arena);
  ast->root = NULL;
}

void ast_destroy(Ast* ast) {
  arena_destroy(ast->arena);
  ast->arena = NULL;
  ast->root = NULL;
}

AstNode* ast_create_literal(Ast* ast, const Token* token, DataType data_type) {
  if (!token) return NULL;

  AstNode* node = arena_alloc(ast->arena, sizeof(AstNode));
  if (!node) return NULL;

  node->type = AST_NODE_LITERAL;
  node->data_type = data_type;
  node->line = token->line;
  node->horizontal_pos = token->horizontal_pos;

  switch (data_type) {
    case TYPE_INT:
      node->data.Literal.value.int_value = token->value.int_value;
      break;

    case TYPE_DOUBLE:
      node->data.Literal.value.fp_value = token->value.fp_value;
      break;

    case TYPE_STRING:
      node->data.Literal.value.str_value =
          arena_strcpy(ast->arena, token->value.str_value);
      if (!node->data.Literal.value.str_value) return NULL;
      break;

    case TYPE_BOOL:
      node->data.Literal.value.bool_value = (token->type == TOKEN_KW_TRUE);
      break;

    default:
      break;
  }
  return node;
}

AstNode* ast_create_identifier(Ast* ast, const Token* token,
                               DataType data_type) {
  if (!token) return NULL;

  AstNode* node = arena_alloc(ast->arena, sizeof(AstNode));

  if (!node) return NULL;

  node->type = AST_NODE_IDENTIFIER;
  node->data_type = data_type;
  node->line = token->line;
  node->horizontal_pos = token->horizontal_pos;
  node->data.Identifier.name = arena_strcpy(ast->arena, token->value.str_value);

  if (!node->data.Identifier.name) return NULL;

  return node;
}

AstNode* ast_create_var_decl(Ast* ast, const Token* token, DataType data_type,
                             bool is_mutable, AstNode* assign_branch) {
  if (!token) return NULL;

  AstNode* node = arena_alloc(ast->arena, sizeof(AstNode));

  if (!node) return NULL;

  node->type = AST_NODE_VAR_DECL;
  node->data_type = data_type;
  node->line = token->line;
  node->horizontal_pos = token->horizontal_pos;
  node->data.VarDecl.name = arena_strcpy(ast->arena, token->value.str_value);
  if (!node->data.VarDecl.name) return NULL;

  node->data.VarDecl.is_mutable = is_mutable;
  node->data.VarDecl.assign_branch = assign_branch;
  return node;
}

AstNode* ast_create_unary_op(Ast* ast, const Token* token, AstNode* op_node) {
  if (!token) return NULL;

  AstNode* node = arena_alloc(ast->arena, sizeof(AstNode));

  if (!node) return NULL;

  node->type = AST_NODE_UNARY_OP;
  node->data_type = TYPE_UNKNOWN;
  node->line = token->line;
  node->horizontal_pos = token->horizontal_pos;
  node->data.UnaryOp.op = token->type;
  node->data.UnaryOp.op_node = op_node;

  return node;
}

AstNode* ast_create_binary_op(Ast* ast, const Token* token,
                              AstNode* left_branch, AstNode* right_branch) {
  if (!token) return NULL;

  AstNode* node = arena_alloc(ast->arena, sizeof(AstNode));

  if (!node) return NULL;

  node->type = AST_NODE_BINARY_OP;
  node->data_type = TYPE_UNKNOWN;
  node->line = token->line;
  node->horizontal_pos = token->horizontal_pos;
  node->data.BinaryOp.op = token->type;
  node->data.BinaryOp.left_branch = left_branch;
  node->data.BinaryOp.right_branch = right_branch;

  return node;
}

AstNode* ast_create_assignment(Ast* ast, const Token* token,
                               AstNode* right_expr) {
  if (!token) return NULL;

  AstNode* node = arena_alloc(ast->arena, sizeof(AstNode));

  if (!node) return NULL;

  node->type = AST_NODE_ASSIGNMENT;
  node->data_type = TYPE_UNKNOWN;
  node->line = token->line;
  node->horizontal_pos = token->horizontal_pos;
  node->data.Assignment.dest_name =
      arena_strcpy(ast->arena, token->value.str_value);
  if (!node->data.Assignment.dest_name) return NULL;

  node->data.Assignment.right_expr = right_expr;

  return node;
}

AstNode* ast_create_if(Ast* ast, const Token* token, AstNode* condition,
                       AstNode* if_branch, AstNode* else_branch) {
  if (!token) return NULL;

  AstNode* node = arena_alloc(ast->arena, sizeof(AstNode));

  if (!node) return NULL;

  node->type = AST_NODE_IF;
  node->data_type = TYPE_UNKNOWN;
  node->line = token->line;
  node->horizontal_pos = token->horizontal_pos;
  node->data.IfStmt.condition = condition;
  node->data.IfStmt.if_branch = if_branch;
  node->data.IfStmt.else_branch = else_branch;

  return node;
}

AstNode* ast_create_while(Ast* ast, const Token* token, AstNode* condition,
                          AstNode* body) {
  if (!token) return NULL;

  AstNode* node = arena_alloc(ast->arena, sizeof(AstNode));

  if (!node) return NULL;

  node->type = AST_NODE_WHILE;
  node->data_type = TYPE_UNKNOWN;
  node->line = token->line;
  node->horizontal_pos = token->horizontal_pos;
  node->data.WhileStmt.condition = condition;
  node->data.WhileStmt.body = body;

  return node;
}

AstNode* ast_create_func_def(Ast* ast, const Token* token, DataType return_type,
                             AstList* params, AstNode* body, bool is_main) {
  if (!token) return NULL;

  AstNode* node = arena_alloc(ast->arena, sizeof(AstNode));

  if (!node) return NULL;

  node->type = AST_NODE_FUNC_DEF;
  node->data_type = TYPE_UNKNOWN;
  node->line = token->line;
  node->horizontal_pos = token->horizontal_pos;
  node->data.FuncDef.name = arena_strcpy(ast->arena, token->value.str_value);
  if (!node->data.FuncDef.name) return NULL;

  node->data.FuncDef.is_main = is_main;
  node->data.FuncDef.return_type = return_type;
  if (!params)
    node->data.FuncDef.params = (AstList){0};
  else
    node->data.FuncDef.params = *params;
  node->data.FuncDef.body = body;

  return node;
}

AstNode* ast_create_call(Ast* ast, const Token* token, AstList* args) {
  if (!token) return NULL;

  AstNode* node = arena_alloc(ast->arena, sizeof(AstNode));

  if (!node) return NULL;

  node->type = AST_NODE_CALL;
  node->data_type = TYPE_UNKNOWN;
  node->line = token->line;
  node->horizontal_pos = token->horizontal_pos;
  node->data.Call.func_name = arena_strcpy(ast->arena, token->value.str_value);
  if (!node->data.Call.func_name) return NULL;

  if (!args)
    node->data.Call.args = (AstList){0};
  else
    node->data.Call.args = *args;

  return node;
}

AstNode* ast_create_return(Ast* ast, const Token* token, AstNode* expr) {
  if (!token) return NULL;

  AstNode* node = arena_alloc(ast->arena, sizeof(AstNode));

  if (!node) return NULL;

  node->type = AST_NODE_RETURN;
  node->data_type = TYPE_UNKNOWN;
  node->line = token->line;
  node->horizontal_pos = token->horizontal_pos;
  node->data.ReturnStmt.expr = expr;

  return node;
}

AstNode* ast_create_param(Ast* ast, const Token* token, DataType data_type) {
  if (!token) return NULL;

  AstNode* node = arena_alloc(ast->arena, sizeof(AstNode));

  if (!node) return NULL;

  node->type = AST_NODE_PARAM;
  node->data_type = data_type;
  node->line = token->line;
  node->horizontal_pos = token->horizontal_pos;
  node->data.Param.name = arena_strcpy(ast->arena, token->value.str_value);
  if (!node->data.Param.name) return NULL;

  return node;
}

AstNode* ast_create_block(Ast* ast, AstList* branch_list) {
  AstNode* node = arena_alloc(ast->arena, sizeof(AstNode));

  if (!node) return NULL;

  node->type = AST_NODE_BLOCK;
  node->data_type = TYPE_UNKNOWN;

  if (branch_list && branch_list->first) {
    node->line = branch_list->first->node->line;
    node->horizontal_pos = branch_list->first->node->horizontal_pos;
  } else {
    node->line = 0;
    node->horizontal_pos = 0;
  }

  if (!branch_list) {
    node->data.Block.branch_list = (AstList){0};
  } else {
    node->data.Block.branch_list = *branch_list;
  }

  return node;
}

AstNode* ast_create_program(Ast* ast, AstList* body) {
  AstNode* node = arena_alloc(ast->arena, sizeof(AstNode));

  if (!node) return NULL;

  node->type = AST_NODE_PROGRAM;
  node->data_type = TYPE_UNKNOWN;

  if (body && body->first) {
    node->line = body->first->node->line;
    node->horizontal_pos = body->first->node->horizontal_pos;
  } else {
    node->line = 0;
    node->horizontal_pos = 0;
  }

  if (!body) {
    node->data.Program.body = (AstList){0};
  } else {
    node->data.Program.body = *body;
  }

  return node;
}

bool ast_list_append(Ast* ast, AstList* list, AstNode* node) {
  if (!list) return false;
  if (!node) return false;

  AstListItem* list_node = arena_alloc(ast->arena, sizeof(AstListItem));
  if (!list_node) return false;

  list_node->next = NULL;
  list_node->node = node;

  if (list->count == 0) {
    list->first = list_node;
  } else {
    list->last->next = list_node;
  }

  list->count++;
  list->last = list_node;

  return true;
}

/**
 * @brief Helper function for ast_print. Turns DataType into printable string.
 *
 * @param type DataType to be converted
 * @return Corresponding string, if TYPE_UNKNOWN returns "[?]"
 */
static const char* get_data_type_name(DataType type) {
  switch (type) {
    case TYPE_INT:
      return "Int";
    case TYPE_DOUBLE:
      return "Double";
    case TYPE_STRING:
      return "String";
    case TYPE_UNIT:
      return "Unit";
    case TYPE_BOOL:
      return "Bool";
    default:
      return "[?]";
  }
}

/**
 * @brief Helper function for ast_print. Used for turning operator types into
 * printable strings
 *
 * @param type Operator type
 * @return Corresponding operator as string, if not operator returns "[?]"
 */
static const char* get_operator(TokenType type) {
  switch (type) {
    case TOKEN_PLUS:
      return "+";

    case TOKEN_MINUS:
      return "-";

    case TOKEN_MULTIPLY:
      return "*";

    case TOKEN_DIVIDE:
      return "/";

    case TOKEN_LT:
      return "<";

    case TOKEN_LTE:
      return "<=";

    case TOKEN_GT:
      return ">";

    case TOKEN_GTE:
      return ">=";

    case TOKEN_EQ:
      return "==";

    case TOKEN_NEQ:
      return "!=";

    default:
      return "[?]";
  }
}

/**
 * @brief Helper function for ast_print. Used for printing indents to stderr.
 *
 * @param indent_amount Number of spaces used for indent
 */
static void print_indent(uint32_t indent_amount) {
  for (uint32_t i = 0; i < indent_amount; i++) {
    fputc(' ', stderr);
  }
}

void ast_print(const AstNode* node, uint32_t indent_amount) {
  print_indent(indent_amount);
  if (!node) {
    fputs("[NULL]\n", stderr);
    return;
  }
  switch (node->type) {
    case AST_NODE_LITERAL:
      fprintf(stderr, "Literal %s: ", get_data_type_name(node->data_type));
      switch (node->data_type) {
        case TYPE_INT:
          fprintf(stderr, "%" PRId64 "\n", node->data.Literal.value.int_value);
          break;

        case TYPE_DOUBLE:
          fprintf(stderr, "%f\n", node->data.Literal.value.fp_value);
          break;

        case TYPE_STRING:
          fprintf(stderr, "%s\n", node->data.Literal.value.str_value);
          break;

        default:
          fprintf(stderr, "()\n");
          break;
      }
      break;

    case AST_NODE_IDENTIFIER:
      fprintf(stderr, "Identifier: %s\n", node->data.Identifier.name);
      break;

    case AST_NODE_VAR_DECL:
      fprintf(stderr, "VarDecl %s %s %s\n",
              node->data.VarDecl.is_mutable ? "var" : "val",
              node->data.VarDecl.name, get_data_type_name(node->data_type));
      ast_print(node->data.VarDecl.assign_branch, indent_amount + 1);
      break;

    case AST_NODE_UNARY_OP:
      fprintf(stderr, "UnaryOp %s\n",
              node->data.UnaryOp.op == TOKEN_MINUS ? "-" : "[?]");
      ast_print(node->data.UnaryOp.op_node, indent_amount + 1);
      break;

    case AST_NODE_BINARY_OP:
      fprintf(stderr, "BinaryOp %s: %s\n", get_operator(node->data.BinaryOp.op),
              get_data_type_name(node->data_type));
      ast_print(node->data.BinaryOp.left_branch, indent_amount + 1);
      ast_print(node->data.BinaryOp.right_branch, indent_amount + 1);
      break;

    case AST_NODE_ASSIGNMENT:
      fprintf(stderr, "%s =\n", node->data.Assignment.dest_name);
      ast_print(node->data.Assignment.right_expr, indent_amount + 1);
      break;

    case AST_NODE_IF:
      fprintf(stderr, "If\n");
      ast_print(node->data.IfStmt.condition, indent_amount + 1);
      ast_print(node->data.IfStmt.if_branch, indent_amount + 2);
      print_indent(indent_amount + 1);
      fprintf(stderr, "else\n");
      ast_print(node->data.IfStmt.else_branch, indent_amount + 2);
      break;

    case AST_NODE_WHILE:
      fprintf(stderr, "While\n");
      ast_print(node->data.WhileStmt.condition, indent_amount + 1);
      ast_print(node->data.WhileStmt.body, indent_amount + 2);
      break;

    case AST_NODE_FUNC_DEF:
      fprintf(stderr, "def %s : %s\n", node->data.FuncDef.name,
              get_data_type_name(node->data.FuncDef.return_type));
      print_indent(indent_amount + 1);
      fprintf(stderr, "Params\n");
      for (AstListItem* item = node->data.FuncDef.params.first; item;
           item = item->next) {
        ast_print(item->node, indent_amount + 2);
      }

      print_indent(indent_amount + 1);
      fprintf(stderr, "Body\n");
      ast_print(node->data.FuncDef.body, indent_amount + 2);
      break;

    case AST_NODE_CALL:
      fprintf(stderr, "Call %s\n", node->data.Call.func_name);
      for (AstListItem* item = node->data.Call.args.first; item;
           item = item->next) {
        ast_print(item->node, indent_amount + 1);
      }
      break;

    case AST_NODE_RETURN:
      fprintf(stderr, "return (%s)\n", get_data_type_name(node->data_type));
      ast_print(node->data.ReturnStmt.expr, indent_amount + 1);
      break;

    case AST_NODE_PARAM:
      fprintf(stderr, "Param: %s %s\n", get_data_type_name(node->data_type),
              node->data.Param.name);
      break;

    case AST_NODE_BLOCK:
      fprintf(stderr, "Block\n");
      for (AstListItem* item = node->data.Block.branch_list.first; item;
           item = item->next) {
        ast_print(item->node, indent_amount + 1);
      }
      break;

    case AST_NODE_PROGRAM:
      fprintf(stderr, "PROGRAM\n");
      for (AstListItem* item = node->data.Program.body.first; item;
           item = item->next) {
        ast_print(item->node, indent_amount + 1);
      }
      break;
  }
}
