// ast.h
// IFJ_IAL_compiler, 18. 10. 2026
// Authors: Michal Knop (xknopmi00)
// Standard: C99
// Header file for abstract syntax tree

#ifndef AST_H
#define AST_H

#include <stdbool.h>

#include "arena.h"
#include "scanner.h"

typedef enum {

  AST_NODE_LITERAL,
  AST_NODE_IDENTIFIER,
  AST_NODE_VAR_DECL,
  AST_NODE_UNARY_OP,
  AST_NODE_BINARY_OP,
  AST_NODE_ASSIGNMENT,
  AST_NODE_IF,
  AST_NODE_WHILE,
  AST_NODE_FUNC_DEF,
  AST_NODE_CALL,
  AST_NODE_RETURN,
  AST_NODE_PROGRAM,

} AstNodeType;

typedef struct AstNode AstNode;
typedef struct AstNodeList AstNodeList;

struct AstNodeList {
  AstNode *node;
  AstNodeList *next;
};

typedef struct Ast {
  Arena *arena;
  AstNode *root;

} Ast;

struct AstNode {
  AstNodeType type;
  size_t line;
  size_t vertical_pos;

  union {
    struct {
      TokenType lit_type;
      TokenValue value;
    } Literal;

    struct {
      char *name;
    } Identifier;

    struct {
      char *name;
      bool is_mutable;
      TokenType type;
      AstNode *assign_branch;
    } VarDecl;

    struct {
      TokenType op;
      AstNode *op_branch;
    } UnaryOp;

    struct {
      TokenType op;
      AstNode *left_branch;
      AstNode *right_branch;
    } BinaryOp;

    struct {
      AstNode *left_expr;
      AstNode *right_expr;
    } Assignment;

    struct {
      AstNode *condition;
      AstNodeList *if_branch;
      AstNodeList *else_branch;
    } IfStmt;

    struct {
      AstNode *condition;
      AstNodeList *body;
    } WhileStmt;

    struct {
      char *name;
      AstNodeList *params;
      TokenType return_type;
      AstNodeList *body;
    } FuncDef;

    struct {
      char *func_name;
      AstNodeList *args;
    } CallStmt;

    struct {
      AstNode *expr;
    } ReturnStmt;

    struct {
      AstNodeList *branch_list;
    } Program;
  } data;
};

Ast ast_init(size_t size);
void ast_reset(Ast *ast);
void ast_destroy(Ast *ast);

AstNode *ast_create_literal(Ast *ast, const Token *token);
AstNode *ast_create_identifier(Ast *ast, const Token *token);

AstNode *ast_create_var_decl(Ast *ast, const Token *token, const TokenType type,
                             bool is_mutable, AstNode *assign_branch);

AstNode *ast_create_unary_op(Ast *ast, const Token *token, AstNode *op_branch);
AstNode *ast_create_binary_op(Ast *ast, const Token *token,
                              AstNode *left_branch, AstNode *right_branch);

AstNode *ast_create_assignment(Ast *ast, const Token *token, AstNode *left_expr,
                               AstNode *right_expr);
AstNode *ast_create_if(Ast *ast, const Token *token, AstNode *condition,
                       AstNodeList *if_branch, AstNodeList *else_branch);
AstNode *ast_create_while(Ast *ast, const Token *token, AstNode *condition,
                          AstNodeList *body);

AstNode *ast_create_func_def(Ast *ast, const Token *token,
                             const TokenType return_type, AstNodeList *params,
                             AstNodeList *body);
AstNode *ast_create_call(Ast *ast, const Token *token, AstNodeList *args);
AstNode *ast_create_return(Ast *ast, const Token *token, AstNode *expr);
AstNode *ast_create_program(Ast *ast, AstNodeList *branch_list);

AstNodeList *ast_list_append(Ast *ast, AstNodeList *list, AstNode *node);

void ast_print(const AstNode *node);

#endif  // AST_H
#define AST_H
