// ast.h
// IFJ_IAL_compiler, 18. 10. 2026
// Authors: Michal Knop (xknopmi00)
// Standard: C99
// Header file for abstract syntax tree

#ifndef AST_H
#define AST_H

#include <stdbool.h>
#include <stdint.h>

#include "arena.h"
#include "scanner.h"
#include "types.h"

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
  AST_NODE_PARAM,
  AST_NODE_BLOCK,
  AST_NODE_PROGRAM

} AstNodeType;

typedef struct AstNode AstNode;
typedef struct AstList AstList;

typedef struct AstListItem {
  AstNode* node;
  struct AstListItem* next;
} AstListItem;

struct AstList {
  AstListItem* first;
  AstListItem* last;
  size_t count;
};

typedef struct Ast {
  Arena* arena;
  AstNode* root;

} Ast;

struct AstNode {
  AstNodeType type;
  DataType data_type;
  size_t line;
  size_t horizontal_pos;

  union {
    struct {
      TokenValue value;
    } Literal;

    struct {
      char* name;
    } Identifier;

    struct {
      char* name;
      bool is_mutable;
      AstNode* assign_branch;
    } VarDecl;

    struct {
      TokenType op;
      AstNode* op_node;
    } UnaryOp;

    struct {
      TokenType op;
      AstNode* left_branch;
      AstNode* right_branch;
    } BinaryOp;

    struct {
      char* dest_name;
      AstNode* right_expr;
    } Assignment;

    struct {
      AstNode* condition;
      AstNode* if_branch;
      AstNode* else_branch;
    } IfStmt;

    struct {
      AstNode* condition;
      AstNode* body;
    } WhileStmt;

    struct {
      char* name;
      bool is_main;
      DataType return_type;
      AstList params;
      AstNode* body;
    } FuncDef;

    struct {
      char* func_name;
      AstList args;
    } Call;

    struct {
      AstNode* expr;
    } ReturnStmt;

    struct {
      char* name;
    } Param;

    struct {
      AstList branch_list;
    } Block;

    struct {
      AstList body;
    } Program;
  } data;
};

bool ast_init(Ast* ast, size_t size);
void ast_reset(Ast* ast);
void ast_destroy(Ast* ast);

AstNode* ast_create_literal(Ast* ast, const Token* token, DataType data_type);
AstNode* ast_create_identifier(Ast* ast, const Token* token,
                               DataType data_type);

AstNode* ast_create_var_decl(Ast* ast, const Token* token, DataType data_type,
                             bool is_mutable, AstNode* assign_branch);

AstNode* ast_create_unary_op(Ast* ast, const Token* token, AstNode* op_node);
AstNode* ast_create_binary_op(Ast* ast, const Token* token,
                              AstNode* left_branch, AstNode* right_branch);

AstNode* ast_create_assignment(Ast* ast, const Token* token,
                               AstNode* right_expr);
AstNode* ast_create_if(Ast* ast, const Token* token, AstNode* condition,
                       AstNode* if_branch, AstNode* else_branch);
AstNode* ast_create_while(Ast* ast, const Token* token, AstNode* condition,
                          AstNode* body);

AstNode* ast_create_func_def(Ast* ast, const Token* token, DataType return_type,
                             AstList* params, AstNode* body, bool is_main);
AstNode* ast_create_call(Ast* ast, const Token* token, AstList* args);
AstNode* ast_create_return(Ast* ast, const Token* token, AstNode* expr);
AstNode* ast_create_param(Ast* ast, const Token* token, DataType data_type);
AstNode* ast_create_block(Ast* ast, AstList* branch_list);
AstNode* ast_create_program(Ast* ast, AstList* body);

/**
 * @brief Appends a node to the end of list, sets first and last accordingly and
 * increments count.
 *
 * @warning Empty list has to be zeroed before first append with
 * AstList list = {0};
 *
 * @param ast Pointer to the ast that the list belongs to
 * @param list Pointer to the list to be modified
 * @param node Pointer to the node that will be appended
 * @return true if successful, false if list or node is NULL or arena allocation
 * failed
 */
bool ast_list_append(Ast* ast, AstList* list, AstNode* node);

void ast_print(const AstNode* node, uint32_t indent_amount);

#endif  // AST_H
