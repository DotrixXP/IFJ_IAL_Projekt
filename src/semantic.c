#include "semantic.h"

#include <stdio.h>
#include <stdlib.h>

#include "ast.h"
#include "error_handler.h"
#include "symtable.h"
#include "types.h"

static bool register_builtin_functions(SymTable* symtable) {
  static DataType any_param[] = {TYPE_ANY};
  static DataType double_param[] = {TYPE_DOUBLE};
  static DataType string_param[] = {TYPE_STRING};
  static DataType int_param[] = {TYPE_INT};
  static DataType substring_params[] = {TYPE_STRING, TYPE_INT, TYPE_INT};
  static DataType ord_params[] = {TYPE_STRING, TYPE_INT};

  static FunctionSymbol builtins[] = {
      {.return_type = TYPE_UNIT,
       .name = "print",
       .normalized_name = "func$print",
       .params_count = 1,
       .params_types = any_param,
       .has_explicit_return_type = true,
       .recursive_state = FUNCTION_VISITED},

      {.return_type = TYPE_STRING,
       .name = "readLine",
       .normalized_name = "func$readLine",
       .has_explicit_return_type = true,
       .recursive_state = FUNCTION_VISITED},

      {.return_type = TYPE_INT,
       .name = "readInt",
       .normalized_name = "func$readInt",
       .has_explicit_return_type = true,
       .recursive_state = FUNCTION_VISITED},

      {.return_type = TYPE_DOUBLE,
       .name = "readDouble",
       .normalized_name = "func$readDouble",
       .has_explicit_return_type = true,
       .recursive_state = FUNCTION_VISITED},

      {.return_type = TYPE_STRING,
       .name = "toStr",
       .normalized_name = "func$toStr",
       .params_count = 1,
       .params_types = any_param,
       .has_explicit_return_type = true,
       .recursive_state = FUNCTION_VISITED},

      {.return_type = TYPE_INT,
       .name = "toInt",
       .normalized_name = "func$toInt",
       .params_count = 1,
       .params_types = double_param,
       .has_explicit_return_type = true,
       .recursive_state = FUNCTION_VISITED},

      {.return_type = TYPE_INT,
       .name = "strLength",
       .normalized_name = "func$strLength",
       .params_count = 1,
       .params_types = string_param,
       .has_explicit_return_type = true,
       .recursive_state = FUNCTION_VISITED},

      {.return_type = TYPE_STRING,
       .name = "subStr",
       .normalized_name = "func$subStr",
       .params_count = 3,
       .params_types = substring_params,
       .has_explicit_return_type = true,
       .recursive_state = FUNCTION_VISITED},

      {.return_type = TYPE_INT,
       .name = "ord",
       .normalized_name = "func$ord",
       .params_count = 2,
       .params_types = ord_params,
       .has_explicit_return_type = true,
       .recursive_state = FUNCTION_VISITED},

      {.return_type = TYPE_STRING,
       .name = "chr",
       .normalized_name = "func$chr",
       .params_count = 1,
       .params_types = int_param,
       .has_explicit_return_type = true,
       .recursive_state = FUNCTION_VISITED},
  };

  for (size_t i = 0; i < sizeof(builtins) / sizeof(builtins[0]); i++) {
    if (!symtable_insert_global_function(symtable, &builtins[i])) {
      return false;
    }
  }
  return true;
}

static FunctionSymbol* get_check_function_from_symtable(SymTable* symtable,
                                               const char* name) {
  char* key = make_func_codegen_name(name);
  if (!key) {
    error_exit(ERR_COMPILER_INTERNAL, "Failed to create function lookup key");
  }

  HashTableSlot* slot = ht_search(symtable->global_table, key);
  free(key);

  if (!slot || !slot->value) {
    error_exit(ERR_SEMANTIC_UNDEF, "Function is not declared");
  }
  return slot->value;
}

static bool register_functions(Ast* ast_tree, SymTable* symtable) {
  if (!ast_tree->root) {
    return true;
  }

  if (ast_tree->root->type != AST_NODE_PROGRAM) {
    return false;
  }

  for (AstListItem* item = ast_tree->root->data.Program.body.first; item;
       item = item->next) {
    AstNode* node = item->node;

    // Checking only global functions (functions are only gloval, so no nested
    // functions needed to check)
    if (node->type != AST_NODE_FUNC_DEF) {
      continue;
    }

    // Allocation of functionSymbol
    FunctionSymbol* function = arena_alloc(ast_tree->arena, sizeof(*function));
    if (!function) return false;

    // Check if the number of parameters is valid
    size_t par_count = node->data.FuncDef.params.count;
    if (par_count > UINT32_MAX || par_count > SIZE_MAX / sizeof(DataType)) {
      return false;
    }

    char* normalized_name =
        arena_make_func_codegen_name(ast_tree->arena, node->data.FuncDef.name);
    if (!normalized_name) {
      return false;
    }

    *function =
        (FunctionSymbol){.return_type = node->data.FuncDef.return_type,
                         .name = node->data.FuncDef.name,
                         .normalized_name = normalized_name,
                         .is_main = node->data.FuncDef.is_main,
                         .params_count = (uint32_t)par_count,
                         .params_types = NULL,
                         .has_explicit_return_type =
                             node->data.FuncDef.return_type != TYPE_UNKNOWN,
                         .recursive_state = FUNCTION_UNVISITED,
                         .ast_node = node};

    // Allocate memory for parameters
    if (par_count > 0) {
      function->params_types = arena_alloc(
          ast_tree->arena, par_count * sizeof(*function->params_types));
      if (!function->params_types) return false;
    }

    // Fill up the parameters
    size_t i = 0;
    for (AstListItem* param = node->data.FuncDef.params.first; param;
         param = param->next) {
      function->params_types[i++] = param->node->data_type;
    }

    // Check if the function is already registered
    FunctionSymbol existing_function;
    if (symtable_query_function(symtable, function->normalized_name,
                                &existing_function)) {
      const char* format = "Function '%s' is already declared";
      int length = snprintf(NULL, 0, format, function->name);
      if (length < 0) return false;

      char* message = malloc((size_t)length + 1);
      if (!message) return false;
      int written =
          snprintf(message, (size_t)length + 1, format, function->name);
      if (written != length) {
        free(message);
        return false;
      }

      error_handler(
          (Error){.code = ERR_SEMANTIC_REDEF,
                  .msg = {.is_dynamic = true, .text.dynamic = message}});
      return false;
    }

    if (!symtable_insert_global_function(symtable, function)) {
      return false;
    }
  }
  return true;
}

static bool declare_variable(const Ast* ast, SymTable* st, const char* name,
                             DataType type, bool is_mutable) {
  if (symtable_lookup_variable_current(st, name)) {
    error_handler(
        (Error){.code = ERR_SEMANTIC_REDEF,
                .msg = {.is_dynamic = false,
                        .text.constant = "Variable is already declared"}});
  }

  VariableSymbol* var = arena_alloc(ast->arena, sizeof(*var));
  if (!var) {
    return false;
  }
  *var = (VariableSymbol){
      .type = type,
      .name = name,
      .normalized_name = arena_make_var_codegen_name(ast->arena, name),
      .is_mutable = is_mutable};

  return var->normalized_name && symtable_insert_variable(st, var);
}

typedef struct FunctionContext {
  const FunctionSymbol* function;
  const struct FunctionContext* caller;
} FunctionContext;

static bool analyze_tree(const Ast* ast, SymTable* symtable, AstNode* node,
                         FunctionContext* func_ctx);

static bool analyze_block_doesnt_contain_boolean(const Ast* ast,
                                                 SymTable* symtable,
                                                 const AstList* list,
                                                 FunctionContext* func_ctx) {
  for (AstListItem* item = list->first; item; item = item->next) {
    AstNode* node = item->node;
    if (!analyze_tree(ast, symtable, node, func_ctx)) {
      return false;
    }

    // TODO: BOOLTHEN
    if (node && node->data_type == TYPE_BOOL) {
      error_handler(
          (Error){.code = ERR_SEMANTIC_TYPES,
                  .msg = {.is_dynamic = false,
                          .text.constant =
                              "Boolean value cannot be used as a statement"}});
    }
  }
  return true;
}

static bool analyze_subtree(const Ast* ast, SymTable* st, const AstList* list,
                            FunctionContext* func_ctx) {
  for (AstListItem* item = list->first; item; item = item->next) {
    if (!analyze_tree(ast, st, item->node, func_ctx)) {
      return false;
    }
  }

  return true;
}

static bool are_types_compatible(DataType first, DataType second) {
  if (first == TYPE_UNKNOWN || second == TYPE_UNKNOWN) {
    return false;
  }

  if (first == second) {
    return true;
  }

  if (first == TYPE_DOUBLE && second == TYPE_INT) {
    return true;
  }

  return false;
}

// Not for If nodes
static DataType get_node_type(const AstNode* node) {
  if (!node) return TYPE_UNIT;

  if (node->type == AST_NODE_VAR_DECL || node->type == AST_NODE_ASSIGNMENT ||
      node->type == AST_NODE_WHILE) {
    return TYPE_UNIT;
  }

  return node->data_type;
}

// Does all branches end with unit type?
static bool block_is_last_unit(const AstNode* node) {
  if (!node) {
    return true;
  }

  if (node->type != AST_NODE_BLOCK) {
    return false;
  }

  if (!node->data.Block.branch_list.last) {
    return true;
  }

  AstNode* last_node = node->data.Block.branch_list.last->node;
  if (!last_node) {
    return true;
  }

  if (last_node->type == AST_NODE_IF) {
    return block_is_last_unit(last_node->data.IfStmt.if_branch) &&
           block_is_last_unit(last_node->data.IfStmt.else_branch);
  }

  return get_node_type(last_node) == TYPE_UNIT;
}

static bool block_every_branches_have_return(const AstNode* node) {
  if (!node) {
    return false;
  }

  if (node->type != AST_NODE_BLOCK || !node->data.Block.branch_list.last) {
    return false;
  }

  AstNode* last_node = node->data.Block.branch_list.last->node;
  if (!last_node) {
    return false;
  }
  if (last_node->type == AST_NODE_RETURN) {
    return true;
  }

  if (last_node->type == AST_NODE_IF) {
    return block_every_branches_have_return(last_node->data.IfStmt.if_branch) &&
           block_every_branches_have_return(last_node->data.IfStmt.else_branch);
  }

  return false;
}

static bool analyze_tree(const Ast* ast, SymTable* symtable, AstNode* node,
                         FunctionContext* func_ctx) {
  if (!node) {
    return true;
  }
  bool result = true;
  switch (node->type) {
    case AST_NODE_LITERAL:
      return true;
    case AST_NODE_IDENTIFIER: {
      VariableSymbol* identifier =
          symtable_lookup_variable(symtable, node->data.Identifier.name);

      if (!identifier) {
        error_handler(
            (Error){.code = ERR_SEMANTIC_UNDEF,
                    .msg = {.is_dynamic = false,
                            .text.constant = "Variable is not declared"}});
      }

      node->data_type = identifier->type;
      return true;
    }
    case AST_NODE_VAR_DECL:

      if (!analyze_tree(ast, symtable, node->data.VarDecl.assign_branch,
                        func_ctx)) {
        return false;
      }

      // TODO: BOOLTHEN
      if (node->data.VarDecl.assign_branch->data_type == TYPE_BOOL) {
        error_handler((Error){
            .code = ERR_SEMANTIC_TYPES,
            .msg = {.is_dynamic = false,
                    .text.constant =
                        "Variable declaration cannot be assigned a boolean "
                        "value"}});
      }

      if (node->data_type == TYPE_UNKNOWN) {
        node->data_type = node->data.VarDecl.assign_branch->data_type;
      } else if (node->data_type !=
                     node->data.VarDecl.assign_branch->data_type &&
                 !(node->data_type == TYPE_DOUBLE &&
                   node->data.VarDecl.assign_branch->data_type == TYPE_INT)) {
        error_handler((Error){
            .code = ERR_SEMANTIC_TYPES,
            .msg = {.is_dynamic = false,
                    .text.constant = "Variable declaration type does not match "
                                     "assignment type"}});
      }

      if (node->data_type == TYPE_UNKNOWN) {
        error_handler((Error){
            .code = ERR_SEMANTIC_TYPES,
            .msg = {.is_dynamic = false,
                    .text.constant = "Variable declaration type is unknown"}});
      }

      if (!declare_variable(ast, symtable, node->data.VarDecl.name,
                            node->data_type, node->data.VarDecl.is_mutable)) {
        error_handler((Error){
            .code = ERR_COMPILER_INTERNAL,
            .msg = {.is_dynamic = false,
                    .text.constant = "Failed to allocate memory for variable "
                                     "symbol"}});
      }
      return true;
    case AST_NODE_UNARY_OP:
      if (!analyze_tree(ast, symtable, node->data.UnaryOp.op_node, func_ctx)) {
        return false;
      }

      node->data_type = node->data.UnaryOp.op_node->data_type;
      if (node->data_type != TYPE_INT && node->data_type != TYPE_DOUBLE) {
        error_handler(
            (Error){.code = ERR_SEMANTIC_TYPES,
                    .msg = {.is_dynamic = false,
                            .text.constant =
                                "Unary operator can only be applied to int or "
                                "double types"}});
      }
      return true;
    case AST_NODE_BINARY_OP: {
      AstNode* left = node->data.BinaryOp.left_branch;
      AstNode* right = node->data.BinaryOp.right_branch;

      if (!analyze_tree(ast, symtable, left, func_ctx) ||
          !analyze_tree(ast, symtable, right, func_ctx)) {
        return false;
      }

      DataType left_type = left->data_type;
      DataType right_type = right->data_type;

      bool is_numeric_operation =
          (left_type == TYPE_INT || left_type == TYPE_DOUBLE) &&
          (right_type == TYPE_INT || right_type == TYPE_DOUBLE);

      switch (node->data.BinaryOp.op) {
        case TOKEN_PLUS:
        case TOKEN_MINUS:
        case TOKEN_MULTIPLY:
        case TOKEN_DIVIDE:
          if (is_numeric_operation) {
            // If either operand is double, it implicitly converts the other to
            // double also.
            node->data_type =
                (left_type == TYPE_DOUBLE || right_type == TYPE_DOUBLE)
                    ? TYPE_DOUBLE
                    : TYPE_INT;
          } else if (left_type == TYPE_STRING && right_type == TYPE_STRING &&
                     node->data.BinaryOp.op == TOKEN_PLUS) {
            node->data_type = TYPE_STRING;
          } else {
            error_handler(
                (Error){.code = ERR_SEMANTIC_TYPES,
                        .msg = {.is_dynamic = false,
                                .text.constant =
                                    "Binary operator can only be applied to "
                                    "numeric types or string concatenation"}});
          }
          break;
        case TOKEN_LT:
        case TOKEN_GT:
        case TOKEN_LTE:
        case TOKEN_GTE:
          if (is_numeric_operation ||
              (left_type == TYPE_STRING && right_type == TYPE_STRING)) {
            node->data_type = TYPE_BOOL;
          } else {
            error_handler(
                (Error){.code = ERR_SEMANTIC_TYPES,
                        .msg = {.is_dynamic = false,
                                .text.constant =
                                    "Comparison operators can only be applied "
                                    "to numeric types or strings"}});
          }
          return true;
        case TOKEN_EQ:
        case TOKEN_NEQ:
          if (is_numeric_operation ||
              (left_type == right_type && left_type != TYPE_UNKNOWN &&
               left_type != TYPE_BOOL)) {
            node->data_type = TYPE_BOOL;
          } else {
            error_handler((Error){
                .code = ERR_SEMANTIC_TYPES,
                .msg = {.is_dynamic = false,
                        .text.constant =
                            "Invalid comparison operand types"}});
          }
          break;
        default:
          error_handler((Error){
              .code = ERR_COMPILER_INTERNAL,
              .msg = {.is_dynamic = false,
                      .text.constant = "Unhandled binary operator in semantic "
                                       "analysis"}});
      }

      return true;
    }
    case AST_NODE_ASSIGNMENT: {
      VariableSymbol* symbol =
          symtable_lookup_variable(symtable, node->data.Assignment.dest_name);
      if (!symbol) {
        error_handler(
            (Error){.code = ERR_SEMANTIC_UNDEF,
                    .msg = {.is_dynamic = false,
                            .text.constant = "Variable is not declared"}});
      }

      if (!symbol->is_mutable) {
        error_handler(
            (Error){.code = ERR_SEMANTIC_CONST_OVERWRITE_ATTEMPT,
                    .msg = {.is_dynamic = false,
                            .text.constant = "Cannot assign to an immutable "
                                             "variable"}});
      }

      if (!analyze_tree(ast, symtable, node->data.Assignment.right_expr,
                        func_ctx)) {
        return false;
      }

      // TODO: BOOLTHEN
      if (node->data.Assignment.right_expr->data_type == TYPE_BOOL) {
        error_handler((Error){
            .code = ERR_SEMANTIC_TYPES,
            .msg = {.is_dynamic = false,
                    .text.constant =
                        "Assignment cannot be assigned a boolean value"}});
      }

      if (!are_types_compatible(symbol->type,
                                node->data.Assignment.right_expr->data_type)) {
        error_handler(
            (Error){.code = ERR_SEMANTIC_TYPES,
                    .msg = {.is_dynamic = false,
                            .text.constant = "Type mismatch in assignment"}});
      }
      node->data_type = TYPE_UNIT;
      return true;
    }
    case AST_NODE_IF:
      if (!analyze_tree(ast, symtable, node->data.IfStmt.condition, func_ctx)) {
        return false;
      }
      if (node->data.IfStmt.condition->data_type != TYPE_BOOL) {
        error_handler((Error){
            .code = ERR_SEMANTIC_TYPES,
            .msg = {.is_dynamic = false,
                    .text.constant = "If condition must be of type bool"}});
      }

      return analyze_tree(ast, symtable, node->data.IfStmt.if_branch,
                          func_ctx) &&
             analyze_tree(ast, symtable, node->data.IfStmt.else_branch,
                          func_ctx);
    case AST_NODE_WHILE:
      if (!analyze_tree(ast, symtable, node->data.WhileStmt.condition,
                        func_ctx)) {
        return false;
      }
      if (node->data.WhileStmt.condition->data_type != TYPE_BOOL) {
        error_handler((Error){
            .code = ERR_SEMANTIC_TYPES,
            .msg = {.is_dynamic = false,
                    .text.constant = "While condition must be of type bool"}});
      }
      return analyze_tree(ast, symtable, node->data.WhileStmt.body, func_ctx);
    case AST_NODE_FUNC_DEF:
      // We enter a new scope for function body
      if (!symtable_enter_new_scope(symtable)) {
        error_handler(
            (Error){.code = ERR_COMPILER_INTERNAL,
                    .msg = {.is_dynamic = false,
                            .text.constant = "Failed to enter new scope"}});
      }

      // Find the function symbol
      FunctionSymbol* function =
          symtable_lookup_function(symtable, node->data.FuncDef.name);

      if (!function) {
        symtable_leave_scope(symtable);
        return false;
      }

      if (function->recursive_state == FUNCTION_VISITED) {
        symtable_leave_scope(symtable);
        return true;
      }

      function->recursive_state = FUNCTION_VISITING;

      FunctionContext function_ctx = {.function = function, .caller = func_ctx};

      // Analyzing parameters
      if (!analyze_subtree(ast, symtable, &node->data.FuncDef.params,
                           &function_ctx)) {
        error_handler(
            (Error){.code = ERR_COMPILER_INTERNAL,
                    .msg = {.is_dynamic = false,
                            .text.constant = "Failed to analyze function "
                                             "parameters"}});
      }

      // Analyzing function body
      AstNode* body_node = node->data.FuncDef.body;
      if ((body_node == NULL) || (body_node->type != AST_NODE_BLOCK)) {
        error_handler(
            (Error){.code = ERR_SEMANTIC_OTHER,
                    .msg = {.is_dynamic = false,
                            .text.constant = "Expected function body"}});
      } else {
        result = analyze_block_doesnt_contain_boolean(
            ast, symtable, &body_node->data.Block.branch_list, &function_ctx);
      }

      if (!result) {
        symtable_leave_scope(symtable);
        return false;
      }

      // Checking for return types
      AstNode* last_branch_node =
          body_node->data.Block.branch_list.last
              ? body_node->data.Block.branch_list.last->node
              : NULL;

      if (last_branch_node && last_branch_node->type == AST_NODE_IF) {
        if (function->has_explicit_return_type) {
          if (function->return_type != TYPE_UNIT &&
              !block_every_branches_have_return(body_node)) {
            error_handler((Error){
                .code = ERR_SEMANTIC_TYPES,
                .msg = {.is_dynamic = false,
                        .text.constant = "Not all branches of the if statement "
                                         "have a return statement"}});
          }
        } else {
          if (!block_is_last_unit(body_node)) {
            error_handler(
                (Error){.code = ERR_SEMANTIC_TYPES,
                        .msg = {.is_dynamic = false,
                                .text.constant =
                                    "Cannot infer non-unit return type from if "
                                    "statement"}});
          }
          function->return_type = TYPE_UNIT;
          node->data.FuncDef.return_type = TYPE_UNIT;
        }
      } else {
        DataType last_data_type = get_node_type(last_branch_node);

        // TODO: BOOLTHEN
        if (last_data_type == TYPE_BOOL) {
          error_handler((Error){
              .code = ERR_SEMANTIC_TYPES,
              .msg = {.is_dynamic = false,
                      .text.constant = "Function cannot return a boolean "
                                       "value"}});
        }

        if (function->has_explicit_return_type) {
          if (!are_types_compatible(function->return_type, last_data_type) &&
              function->return_type != TYPE_UNIT) {
            error_handler((Error){
                .code = ERR_SEMANTIC_TYPES,
                .msg = {.is_dynamic = false,
                        .text.constant = "Function return type does not "
                                         "match the type of the last "
                                         "statement in the function body"}});
          }
        } else {
          if (last_data_type == TYPE_UNKNOWN) {
            error_handler((Error){
                .code = ERR_SEMANTIC_TYPES,
                .msg = {.is_dynamic = false,
                        .text.constant = "Cannot infer valid return type for "
                                         "function"}});
          }
          function->return_type = last_data_type;
          node->data.FuncDef.return_type = last_data_type;
        }
      }

      symtable_leave_scope(symtable);
      function->recursive_state = FUNCTION_VISITED;
      return result;
    case AST_NODE_CALL:
      if (!analyze_subtree(ast, symtable, &node->data.Call.args, func_ctx)) {
        return false;
      }

      FunctionSymbol* funcSymbol =
          get_check_function_from_symtable(symtable, node->data.Call.func_name);

      if (funcSymbol->recursive_state == FUNCTION_VISITING) {
        for (const FunctionContext* ctx = func_ctx; ctx; ctx = ctx->caller) {
          if (!ctx->function->has_explicit_return_type) {
            error_handler(
                (Error){.code = ERR_SEMANTIC_TYPES,
                        .msg = {.is_dynamic = false,
                                .text.constant =
                                    "Recursive function call to a function "
                                    "without explicit return type"}});
          }
          if (ctx->function == funcSymbol) {
            break;
          }
        }
      }
      // Only for user functions that were not analyzed yet
      else if (funcSymbol->recursive_state == FUNCTION_UNVISITED &&
               funcSymbol->ast_node) {
        Stack* current_scope = symtable->scopes;

        // We create a new stack for the function call
        symtable->scopes = stack_init();
        if (symtable->scopes == NULL) {
          error_handler((Error){
              .code = ERR_COMPILER_INTERNAL,
              .msg = {.is_dynamic = false,
                      .text.constant =
                          "Failed to create new scope for function call"}});
        }

        result = analyze_tree(ast, symtable, funcSymbol->ast_node, func_ctx);
        stack_destroy(symtable->scopes);
        symtable->scopes = current_scope;
        if (!result) {
          return false;
        }
      }

      if (node->data.Call.args.count != funcSymbol->params_count) {
        error_handler((Error){
            .code = ERR_SEMANTIC_ARGUMENTS,
            .msg = {.is_dynamic = false,
                    .text.constant = "Function call argument count does "
                                     "not match function definition"}});
      }

      // Check argument types
      size_t i = 0;
      for (AstListItem* arg_item = node->data.Call.args.first; arg_item;
           arg_item = arg_item->next, i++) {
        AstNode* arg_node = arg_item->node;
        DataType expected_type = funcSymbol->params_types[i];
        DataType actual_type = arg_node->data_type;
        if (actual_type == TYPE_UNKNOWN || actual_type == TYPE_BOOL) {
          error_handler(
              (Error){.code = ERR_SEMANTIC_ARGUMENTS,
                      .msg = {.is_dynamic = false,
                              .text.constant = "Function call argument type is "
                                               "unknown or boolean"}});
        }

        if (expected_type != TYPE_ANY &&
            !are_types_compatible(expected_type, actual_type)) {
          error_handler((Error){
              .code = ERR_SEMANTIC_ARGUMENTS,
              .msg = {.is_dynamic = false,
                      .text.constant = "Function call argument type does not "
                                       "match function definition"}});
        }
      }
      node->data_type = funcSymbol->return_type;
      return true;
    case AST_NODE_RETURN: {
      const FunctionSymbol* current_function = func_ctx->function;
      if (!current_function) {
        error_handler(
            (Error){.code = ERR_SEMANTIC_OTHER,
                    .msg = {.is_dynamic = false,
                            .text.constant =
                                "Return statement outside of a function"}});
      }

      if (!current_function->has_explicit_return_type) {
        error_handler(
            (Error){.code = ERR_SEMANTIC_TYPES,
                    .msg = {.is_dynamic = false,
                            .text.constant = "Return statement in function "
                                             "without explicit return type"}});
      }

      DataType actual_return_type = TYPE_UNIT;
      if (node->data.ReturnStmt.expr) {
        if (!analyze_tree(ast, symtable, node->data.ReturnStmt.expr,
                          func_ctx)) {
          return false;
        }
        actual_return_type = node->data.ReturnStmt.expr->data_type;
      }

      // TODO: BOOLTHEN
      if (actual_return_type == TYPE_BOOL) {
        error_handler((Error){
            .code = ERR_SEMANTIC_TYPES,
            .msg = {.is_dynamic = false,
                    .text.constant =
                        "Return statement cannot return a boolean value"}});
      }

      if (actual_return_type == TYPE_UNKNOWN) {
        error_handler((Error){
            .code = ERR_SEMANTIC_TYPES,
            .msg = {.is_dynamic = false,
                    .text.constant =
                        "Return statement cannot return an unknown type"}});
      }

      if (current_function->return_type != TYPE_UNIT &&
          !are_types_compatible(current_function->return_type,
                                actual_return_type)) {
        error_handler(
            (Error){.code = ERR_SEMANTIC_TYPES,
                    .msg = {.is_dynamic = false,
                            .text.constant =
                                "Return statement type does not match function "
                                "return type"}});
      }

      node->data_type = current_function->return_type;
      return true;
    }
    case AST_NODE_PARAM:
      return declare_variable(ast, symtable, node->data.Param.name,
                              node->data_type,
                              false);  // Parameters are immutable
    case AST_NODE_BLOCK:
      if (!symtable_enter_new_scope(symtable)) {
        error_handler(
            (Error){.code = ERR_COMPILER_INTERNAL,
                    .msg = {.is_dynamic = false,
                            .text.constant = "Failed to enter new scope"}});
      }

      result = analyze_block_doesnt_contain_boolean(
          ast, symtable, &node->data.Block.branch_list, func_ctx);
      symtable_leave_scope(symtable);
      return result;
    case AST_NODE_PROGRAM: {
      ErrorCode error_code = 0;
      FunctionSymbol* entrypoint =
          symtable_check_entrypoint(symtable, &error_code);
      if (!entrypoint) {
        switch (error_code) {
          case ERR_SEMANTIC_UNDEF:
            error_handler((Error){
                .code = ERR_SEMANTIC_UNDEF,
                .msg = {.is_dynamic = false,
                        .text.constant = "No entry point (main function) "
                                         "found in the program"}});
            break;
          case ERR_SEMANTIC_REDEF:
            error_handler((Error){
                .code = ERR_SEMANTIC_REDEF,
                .msg = {.is_dynamic = false,
                        .text.constant = "Multiple entry points (main "
                                         "functions) found in the program"}});
            break;
          case ERR_SEMANTIC_ARGUMENTS:
            error_handler(
                (Error){.code = ERR_SEMANTIC_ARGUMENTS,
                        .msg = {.is_dynamic = false,
                                .text.constant = "Entry point (main function) "
                                                 "must not have parameters"}});
            break;
          default:
            error_handler((Error){
                .code = ERR_COMPILER_INTERNAL,
                .msg = {.is_dynamic = false,
                        .text.constant = "Unhandled error while checking "
                                         "entry point"}});
        }
      }
      if (!analyze_subtree(ast, symtable, &node->data.Program.body, func_ctx)) {
        return false;
      }

      if (entrypoint->return_type != TYPE_UNIT) {
        error_handler((Error){
            .code = ERR_SEMANTIC_TYPES,
            .msg = {
                .is_dynamic = false,
                .text.constant =
                    "Entry point (main function) must have return type unit"}});
      }

      return true;
    }
    default:
      break;
  }
  return true;
}

static bool is_in_recursive_cycle(SymTable* symtable, AstNode* node,
                                  const FunctionSymbol* target);

static bool list_is_in_recursive_cycle(SymTable* symtable, const AstList* list,
                                       const FunctionSymbol* target) {
  for (AstListItem* item = list->first; item; item = item->next) {
    if (is_in_recursive_cycle(symtable, item->node, target)) {
      return true;
    }
  }
  return false;
}

static bool is_in_recursive_cycle(SymTable* symtable, AstNode* node,
                                  const FunctionSymbol* target_func) {
  if (!target_func) {
    return false;
  }

  if (!node) {
    return false;
  }

  switch (node->type) {
    case AST_NODE_CALL: {
      if (list_is_in_recursive_cycle(symtable, &node->data.Call.args,
                                     target_func)) {
        return true;
      }

      FunctionSymbol* called =
          get_check_function_from_symtable(symtable, node->data.Call.func_name);

      if (called == target_func) {
        return true;
      }

      if (!called->ast_node || called->recursion_search_start == target_func) {
        return false;
      }

      called->recursion_search_start = target_func;
      return is_in_recursive_cycle(
          symtable, called->ast_node->data.FuncDef.body, target_func);
    }
    case AST_NODE_BLOCK:
      return list_is_in_recursive_cycle(symtable, &node->data.Block.branch_list,
                                        target_func);
    case AST_NODE_VAR_DECL:
      return is_in_recursive_cycle(symtable, node->data.VarDecl.assign_branch,
                                   target_func);
    case AST_NODE_ASSIGNMENT:
      return is_in_recursive_cycle(symtable, node->data.Assignment.right_expr,
                                   target_func);
    case AST_NODE_UNARY_OP:
      return is_in_recursive_cycle(symtable, node->data.UnaryOp.op_node,
                                   target_func);
    case AST_NODE_BINARY_OP:
      return is_in_recursive_cycle(symtable, node->data.BinaryOp.left_branch,
                                   target_func) ||
             is_in_recursive_cycle(symtable, node->data.BinaryOp.right_branch,
                                   target_func);
    case AST_NODE_IF:
      return is_in_recursive_cycle(symtable, node->data.IfStmt.condition,
                                   target_func) ||
             is_in_recursive_cycle(symtable, node->data.IfStmt.if_branch,
                                   target_func) ||
             is_in_recursive_cycle(symtable, node->data.IfStmt.else_branch,
                                   target_func);
    case AST_NODE_WHILE:
      return is_in_recursive_cycle(symtable, node->data.WhileStmt.condition,
                                   target_func) ||
             is_in_recursive_cycle(symtable, node->data.WhileStmt.body,
                                   target_func);
    case AST_NODE_RETURN:
      return is_in_recursive_cycle(symtable, node->data.ReturnStmt.expr,
                                   target_func);
    default:
      return false;
  }
}

static void check_recursive_return_types(Ast* ast, SymTable* symtable) {
  if (!ast->root || ast->root->type != AST_NODE_PROGRAM) {
    return;
  }

  // FOr all functions in program
  const AstList* functions = &ast->root->data.Program.body;

  for (AstListItem* item = functions->first; item; item = item->next) {
    if (item->node->type != AST_NODE_FUNC_DEF) {
      continue;
    }

    // Get function from symtable
    FunctionSymbol* target =
        symtable_lookup_function(symtable, item->node->data.FuncDef.name);

    if (!target) {
      error_exit(ERR_COMPILER_INTERNAL,
                 "Function symbol not found in symbol table");
    }

    if (target->has_explicit_return_type) {
      continue;
    }

    target->recursion_search_start = target;

    if (is_in_recursive_cycle(symtable, target->ast_node->data.FuncDef.body,
                              target)) {
      error_exit(ERR_SEMANTIC_TYPES,
                 "Recursive function requires explicit return type");
    }
  }
}

void semantic_analyze(Ast* ast_tree, SymTable* symtable) {
  if (!register_builtin_functions(symtable)) {
    error_handler((Error){
        .code = ERR_COMPILER_INTERNAL,
        .msg = {.is_dynamic = false,
                .text.constant = "Failed to register builtin functions"}});
  }

  if (!register_functions(ast_tree, symtable)) {
    error_handler(
        (Error){.code = ERR_COMPILER_INTERNAL,
                .msg = {.is_dynamic = false,
                        .text.constant = "Failed to register functions"}});
  }

  check_recursive_return_types(ast_tree, symtable);

  FunctionContext func_ctx = {0};
  if (!analyze_tree(ast_tree, symtable, ast_tree->root, &func_ctx)) {
    error_handler((Error){
        .code = ERR_COMPILER_INTERNAL,
        .msg = {.is_dynamic = false,
                .text.constant =
                    "Failed to analyze AST tree - unhandled semantic error"}});
  }
}
