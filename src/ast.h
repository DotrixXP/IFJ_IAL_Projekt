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

/**
 * @struct AstListItem
 * @brief Item in AstList. Items are singly linked.
 *
 */
typedef struct AstListItem {
  AstNode* node;
  struct AstListItem* next;
} AstListItem;

/**
 * @struct AstList
 * @brief Container for AstListItems. Holds counter and pointer to the first and
 * last item.
 *
 */
struct AstList {
  AstListItem* first;
  AstListItem* last;
  size_t count;
};

/**
 * @struct Ast
 * @brief Holds root of the ast tree and arena for every allocation.
 *
 * @warning Ast has to be initializes and must not be NULL before it is used in
 * any function
 *
 */
typedef struct Ast {
  Arena* arena;
  AstNode* root;

} Ast;

/**
 * @struct AstNode
 * @brief Represents one node in ast. Correct struct in data is chosen based on
 * type.
 *
 */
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

/**
 * @brief Initializer for ast. Creates a new arena for an ast.
 *
 * @param ast Pointer to the ast
 * @param size Minimal size of first chunk in arena.
 * @return true if allocation was successful, false if allocation failed
 */
bool ast_init(Ast* ast, size_t size);
/**
 * @brief Resets the whole ast tree and arena. All previously created nodes are
 * destroyed.
 *
 * @param ast Pointer to the ast
 */
void ast_reset(Ast* ast);
/**
 * @brief Frees the whole ast. All previously created nodes are destroyed and
 * shouldn't be used.
 *
 * @param ast Pointer to the ast
 */
void ast_destroy(Ast* ast);
/**
 * @brief Creates a literal node and initializes it based on given token and
 * data_type.
 *
 * @note String is copied to node and value in token can be freed.
 *
 * @param ast Pointer to the ast
 * @param token Contains a literal value (Int, Double, String)
 * @param data_type Data type of the literal (must match data stored in token,
 * if Unit or UNKNOWN token holds only line and horizontal position)
 * @return Pointer to the created ast node, NULL if token is NULL, if allocation
 * failed, string copying failed or for String value if str_value is NULL
 */
AstNode* ast_create_literal(Ast* ast, const Token* token, DataType data_type);
/**
 * @brief Creates an identifier node and initializes it from data in token and
 * data_type.
 *
 * @note String is copied to node and value in token can be freed.
 *
 * @param ast Pointer to the ast
 * @param token Token containing the identifier name
 * @param data_type Data type of the identifier
 * @return Pointer to the created node, NULL if token is NULL, allocation failed
 * or copying the name failed
 */
AstNode* ast_create_identifier(Ast* ast, const Token* token,
                               DataType data_type);
/**
 * @brief Creates a variable declaration node and initializes it
 *
 * @note String is copied to node and value in token can be freed.
 *
 * @param ast Pointer to the ast
 * @param token Token containing the name of the variable
 * @param data_type Data type of the variable
 * @param is_mutable Flag if the variable is mutable or not
 * @param assign_branch Ast node branch containing the right side of the
 * assignment
 * @return Pointer to the created node, NULL if token is NULL, allocation failed
 * or copying the name failed
 */
AstNode* ast_create_var_decl(Ast* ast, const Token* token, DataType data_type,
                             bool is_mutable, AstNode* assign_branch);
/**
 * @brief Creates a unary operator node and initializes it
 *
 * @note DataType of this node is initialized to TYPE_UNKNOWN, semantic analysis
 * fills it in
 *
 * @param ast Pointer to the ast
 * @param token Token containing the operator
 * @param op_node Node that this operator applies to
 * @return Pointer to the created node, NULL if token is NULL or allocation
 * failed
 */
AstNode* ast_create_unary_op(Ast* ast, const Token* token, AstNode* op_node);
/**
 * @brief Creates a binary operator node and initializes it
 *
 * @note DataType of this node is initialized to TYPE_UNKNOWN, semantic analysis
 * fills it in
 *
 * @param ast Pointer to the ast
 * @param token Token containing the operator
 * @param left_branch Left side of the operation
 * @param right_branch Right side of the operation
 * @return Pointer to the created node, NULL if token is NULL or allocation
 * failed
 */
AstNode* ast_create_binary_op(Ast* ast, const Token* token,
                              AstNode* left_branch, AstNode* right_branch);
/**
 * @brief Creates an assignment node and initializes it
 *
 * @note String is copied to node and value in token can be freed.
 *
 * @note DataType of this node is initialized to TYPE_UNKNOWN, semantic analysis
 * fills it in
 *
 * @param ast Pointer to the ast
 * @param token Token containing the name of the assigned variable
 * @param right_expr Right side of the assignment expression
 * @return Pointer to the created node, NULL if token is NULL, allocation failed
 * or copying the name failed
 */
AstNode* ast_create_assignment(Ast* ast, const Token* token,
                               AstNode* right_expr);
/**
 * @brief Creates an if node and initializes it
 *
 * @note DataType of this node is initialized to TYPE_UNKNOWN, semantic analysis
 * fills it in
 *
 * @param ast Pointer to the ast
 * @param token Token containing the line and horizontal position in code
 * @param condition Condition node for if statement
 * @param if_branch Branch if condition == true
 * @param else_branch Branch if condition == false
 * @return Pointer to the created node, NULL if token is NULL or allocation
 * failed
 */
AstNode* ast_create_if(Ast* ast, const Token* token, AstNode* condition,
                       AstNode* if_branch, AstNode* else_branch);
/**
 * @brief Creates a While node and initializes it
 *
 * @note DataType of this node is initialized to TYPE_UNKNOWN, semantic analysis
 * fills it in
 *
 * @param ast Pointer to the ast
 * @param token Token containing the line and horizontal position in code
 * @param condition Condition for while statement
 * @param body Body of the while statement
 * @return Pointer to the created node, NULL if token is NULL or allocation
 * failed
 */
AstNode* ast_create_while(Ast* ast, const Token* token, AstNode* condition,
                          AstNode* body);
/**
 * @brief Creates a function definition node and initializes it.
 *
 * @note String is copied to node and value in token can be freed.
 *
 * @note DataType of this node is initialized to TYPE_UNKNOWN, semantic analysis
 * fills it in
 *
 * @warning The list is copied by value. All changes after node is created will
 * not be made in the node itself
 *
 * @param ast Pointer to the ast
 * @param token Token containing the name of the function
 * @param return_type Return type of the function
 * @param params Parameters of the function. If NULL creates zeroed list.
 * @param body Body of the function
 * @param is_main Flag if the function is main or not
 * @return Pointer to the created node, NULL if token is NULL, allocation failed
 * or name copying failed
 */
AstNode* ast_create_func_def(Ast* ast, const Token* token, DataType return_type,
                             AstList* params, AstNode* body, bool is_main);
/**
 * @brief Creates a function call node and initializes it.
 *
 * @note String is copied to node and value in token can be freed.
 *
 * @note DataType of this node is initialized to TYPE_UNKNOWN, semantic analysis
 * fills it in. Return type is stored in return_type.
 *
 * @warning The list is copied by value. All changes after node is created will
 * not be made in the node itself
 *
 * @param ast Pointer to the ast
 * @param token Token containing the name of called function.
 * @param args List of arguments for the function. If NULL creates zeroed list.
 * @return Pointer to the created node, NULL if token is NULL, allocation failed
 * or name copying failed
 */
AstNode* ast_create_call(Ast* ast, const Token* token, AstList* args);
/**
 * @brief Creates a return statement node and initializes it.
 *
 * @note DataType of this node is initialized to TYPE_UNKNOWN, semantic analysis
 * fills it in
 *
 * @param ast Pointer to the ast
 * @param token Token containing the line and horizontal position in code
 * @param expr Expression to be returned. May be NULL for return without value
 * @return Pointer to the created node, NULL if token is NULL or allocation
 * failed
 */
AstNode* ast_create_return(Ast* ast, const Token* token, AstNode* expr);
/**
 * @brief Creates a function parameter node and initializes it
 *
 * @note String is copied to node and value in token can be freed.
 *
 * @param ast Pointer to the ast
 * @param token Token containing parameter name
 * @param data_type Data type of the parameter
 * @return Pointer to the created node, NULL if token is NULL, allocation failed
 * or name copying failed
 */
AstNode* ast_create_param(Ast* ast, const Token* token, DataType data_type);
/**
 * @brief Creates a code block node containing list of commands. Node is
 * initialized.
 *
 * @note Block derives line and horizontal position from first item in its list.
 * If the list is empty both are set to 0.
 *
 * @note DataType of this node is initialized to TYPE_UNKNOWN, semantic analysis
 * fills it in
 *
 * @warning The list is copied by value. All changes after node is created will
 * not be made in the node itself
 *
 * @param ast Pointer to the ast
 * @param branch_list List of commands (branches). If NULL creates zeroed list
 * @return Pointer to the created node, NULL if allocation failed
 */
AstNode* ast_create_block(Ast* ast, AstList* branch_list);
/**
 * @brief Creates a program node and initializes it. This node represents start
 * of the program and holds list of all functions
 *
 * @note Program derives line and horizontal position from first item in its
 * list. If the list is empty both are set to 0.
 *
 * @note DataType of this node is initialized to TYPE_UNKNOWN, semantic analysis
 * fills it in
 *
 * @warning The list is copied by value. All changes after node is created will
 * not be made in the node itself
 *
 * @param ast Pointer to the ast
 * @param body List of all functions in program
 * @return Pointer to the created node, NULL if allocation failed
 */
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
/**
 * @brief Prints given tree to the stderr.
 *
 * @param node Node to be printed
 * @param indent_amount Number of spaces used to indent each node. Each nested
 * level adds one or more spaces.
 */
void ast_print(const AstNode* node, uint32_t indent_amount);

#endif  // AST_H
