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
       .has_explicit_return_type = true},

      {.return_type = TYPE_STRING,
       .name = "readLine",
       .normalized_name = "func$readLine",
       .has_explicit_return_type = true},

      {.return_type = TYPE_INT,
       .name = "readInt",
       .normalized_name = "func$readInt",
       .has_explicit_return_type = true},

      {.return_type = TYPE_DOUBLE,
       .name = "readDouble",
       .normalized_name = "func$readDouble",
       .has_explicit_return_type = true},

      {.return_type = TYPE_STRING,
       .name = "toStr",
       .normalized_name = "func$toStr",
       .params_count = 1,
       .params_types = any_param,
       .has_explicit_return_type = true},

      {.return_type = TYPE_INT,
       .name = "toInt",
       .normalized_name = "func$toInt",
       .params_count = 1,
       .params_types = double_param,
       .has_explicit_return_type = true},

      {.return_type = TYPE_INT,
       .name = "strLength",
       .normalized_name = "func$strLength",
       .params_count = 1,
       .params_types = string_param,
       .has_explicit_return_type = true},

      {.return_type = TYPE_STRING,
       .name = "subStr",
       .normalized_name = "func$subStr",
       .params_count = 3,
       .params_types = substring_params,
       .has_explicit_return_type = true},

      {.return_type = TYPE_INT,
       .name = "ord",
       .normalized_name = "func$ord",
       .params_count = 2,
       .params_types = ord_params,
       .has_explicit_return_type = true},

      {.return_type = TYPE_STRING,
       .name = "chr",
       .normalized_name = "func$chr",
       .params_count = 1,
       .params_types = int_param,
       .has_explicit_return_type = true},
  };

  for (size_t i = 0; i < sizeof(builtins) / sizeof(builtins[0]); i++) {
    if (!symtable_insert_global_function(symtable, &builtins[i])) {
      return false;
    }
  }
  return true;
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

    // FIXME: MEMORY LEAK: normalized_name is not freed in symtable
    char* normalized_name = make_func_codegen_name(node->data.FuncDef.name);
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
                             node->data.FuncDef.return_type != TYPE_UNKNOWN};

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
    if (symtable_query_global_function(symtable, function->normalized_name,
                                       &existing_function)) {
      const char* format = "Function '%s' is already declared";
      free(normalized_name);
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

static bool declare_variable(Ast* ast, SymTable* st, const char* name,
                             DataType type, bool is_mutable) {
  if (symtable_lookup_variable_current(st, name)) {
    error_handler(
        (Error){.code = ERR_SEMANTIC_REDEF,
                .msg = {.is_dynamic = false,
                        .text.constant = "Variable is already declared"}});
    return false;
  }

  VariableSymbol* var = arena_alloc(ast->arena, sizeof(*var));
  if (!var) {
    return false;
  }
  *var = (VariableSymbol){.type = type,
                          .name = name,
                          .normalized_name = make_var_codegen_name(name),
                          .is_mutable = is_mutable};

  return var->normalized_name && symtable_insert_variable(st, var);
}

void semantic_analyze(Ast* ast_tree, SymTable* symtable) {
  if (!register_builtin_functions(symtable)) {
    error_handler((Error){
        .code = ERR_COMPILER_INTERNAL,
        .msg = {.is_dynamic = false,
                .text.constant = "Failed to register builtin functions"}});
  }

  // TODO: Semantic errors
  if (!register_functions(ast_tree, symtable)) {
    error_handler(
        (Error){.code = ERR_COMPILER_INTERNAL,
                .msg = {.is_dynamic = false,
                        .text.constant = "Failed to register functions"}});
  }
}
