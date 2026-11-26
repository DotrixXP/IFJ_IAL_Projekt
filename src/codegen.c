// codegen.c
// IFJ_IAL_compiler, 10. 11. 2026
// Authors: Matej Stanicek (xstanim00)
// Standard: C99
// Implementation of code generation into ifj26code

#include "codegen.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "builtin_func_transl.h"
#include "types.h"

#define LABEL_BUFFER_SIZE 64
#define LITERAL_BUFFER_SIZE 256

// registers used for stack operations and temp vars
#define TMP1 "LF@$t1"
#define TMP2 "LF@$t2"
#define TMP3 "LF@$t3"
#define DISCARD "GF@$discard"

/**
 * @brief One visible variable: maps a source name to its IFJcode26 variable.
 */
typedef struct {
  const char* name;  // source name, owned by the AST arena
  bool is_param;     // parameter -> LF@%<id>, local -> LF@<name>$<id>
  size_t id;
  DataType type;
} CGBinding;

/**
 * @brief State of the code generator.
 *
 * @note Zero-initialize it (CGContext ctx = {.output = f};), all optional
 * fields are then in a valid empty state.
 */
typedef struct {
  FILE* output;
  size_t next_label;
  bool failed;

  // whole program, use for function lookup
  const AstNode* program;
  // currenct func that's being generated
  const AstNode* current_func;
  size_t next_var_id;

  // scope stack of variables, used so shadowing works
  CGBinding* bindings;
  size_t binding_count;
  size_t binding_capacity;

  // flags to generate builtins if they are used
  bool uses_read_int;
  bool uses_read_double;
  bool uses_sub_str;
  bool uses_ord;
  bool uses_read_bool;
  bool uses_bool_to_str;

} CGContext;

typedef struct {
  char operand[LITERAL_BUFFER_SIZE];
  DataType type;
} ExprResult;

typedef enum {
  BUILTIN_PRINT,
  BUILTIN_READ_LINE,
  BUILTIN_READ_INT,
  BUILTIN_READ_DOUBLE,
  BUILTIN_TO_STR,
  BUILTIN_TO_INT,
  BUILTIN_READ_BOOL,
  BUILTIN_STR_LENGTH,
  BUILTIN_SUB_STR,
  BUILTIN_ORD,
  BUILTIN_CHR
} BuiltinKind;

static const struct {
  const char* name;
  BuiltinKind kind;
  DataType return_type;
} BUILTINS[] = {
    {"print", BUILTIN_PRINT, TYPE_UNIT},
    {"readLine", BUILTIN_READ_LINE, TYPE_STRING},
    {"readInt", BUILTIN_READ_INT, TYPE_INT},
    {"readDouble", BUILTIN_READ_DOUBLE, TYPE_DOUBLE},
    {"toStr", BUILTIN_TO_STR, TYPE_STRING},
    {"toInt", BUILTIN_TO_INT, TYPE_INT},
    {"readBoolean", BUILTIN_READ_BOOL, TYPE_BOOL},
    {"strLength", BUILTIN_STR_LENGTH, TYPE_INT},
    {"subStr", BUILTIN_SUB_STR, TYPE_STRING},
    {"ord", BUILTIN_ORD, TYPE_INT},
    {"chr", BUILTIN_CHR, TYPE_STRING},
};

// ---------
// Helpers
// ---------

static bool emit_line(CGContext* context, const char* format, ...) {
  va_list args;
  va_start(args, format);

  int result = vfprintf(context->output, format, args);
  va_end(args);

  if (result < 0 || fprintf(context->output, "\n") < 0) {
    context->failed = true;
    return false;
  }

  return true;
}

static bool emit_owned(CGContext* context, char* code) {
  if (code == NULL) {
    context->failed = true;
    return false;
  }

  if (!context->failed && fputs(code, context->output) == EOF) {
    context->failed = true;
  }

  free(code);
  return !context->failed;
}

static bool make_label_name(CGContext* context, char* buffer,
                            const char* prefix, size_t buffer_size) {
  int written =
      snprintf(buffer, buffer_size, "$%s%zu", prefix, context->next_label);
  if (written < 0 || (size_t)written >= buffer_size) {
    context->failed = true;
    return false;
  }

  context->next_label++;
  return true;
}

static bool emit_label(CGContext* context, const char* label) {
  return emit_line(context, "LABEL %s", label);
}

static bool emit_jump(CGContext* context, const char* label) {
  return emit_line(context, "JUMP %s", label);
}

static bool emit_defvar(CGContext* context, const char* var_name) {
  return emit_line(context, "DEFVAR %s", var_name);
}

// ---------
// Literals
// ---------

static bool needs_escape(unsigned char character) {
  return character <= 32 || character == '#' || character == '\\';
}

static bool internal_generate_literal(CGContext* context, const AstNode* node,
                                      ExprResult* result) {
  int written;
  result->type = node->data_type;

  // TYPE_STRING is handled separately to not be limited by a buffer

  switch (node->data_type) {
    case TYPE_INT:
      written = snprintf(result->operand, LITERAL_BUFFER_SIZE, "int@%" PRId64,
                         node->data.Literal.value.int_value);
      break;
    case TYPE_DOUBLE:
      written = snprintf(result->operand, LITERAL_BUFFER_SIZE, "float@%a",
                         node->data.Literal.value.fp_value);
      break;
    case TYPE_UNIT:
      written = snprintf(result->operand, LITERAL_BUFFER_SIZE, "nil@nil");
      break;
    case TYPE_BOOL:
      written =
          snprintf(result->operand, LITERAL_BUFFER_SIZE, "bool@%s",
                   node->data.Literal.value.bool_value ? "true" : "false");
      break;
    default:
      context->failed = true;
      return false;
  }

  if (written < 0 || (size_t)written >= LITERAL_BUFFER_SIZE) {
    context->failed = true;
    return false;
  }

  return true;
}

// pushes string directly to the output, no temp buffer is used
static bool emit_push_string(CGContext* context, const char* value) {
  if (context->failed || value == NULL) {
    context->failed = true;
    return false;
  }

  FILE* out = context->output;
  if (fputs("PUSHS string@", out) == EOF) {
    context->failed = true;
    return false;
  }

  for (const unsigned char* c = (const unsigned char*)value; *c != '\0'; c++) {
    int status = needs_escape(*c) ? fprintf(out, "\\%03u", *c) : fputc(*c, out);
    if (status < 0) {
      context->failed = true;
      return false;
    }
  }

  if (fputc('\n', out) == EOF) {
    context->failed = true;
    return false;
  }

  return true;
}

static bool gen_literal(CGContext* context, const AstNode* node) {
  if (node->data_type == TYPE_STRING) {
    return emit_push_string(context, node->data.Literal.value.str_value);
  }

  ExprResult result;
  if (!internal_generate_literal(context, node, &result)) {
    return false;
  }

  return emit_line(context, "PUSHS %s", result.operand);
}

// ---------
// Scopes
// ---------

static bool scope_bind(CGContext* context, const char* name, bool is_param,
                       size_t id, DataType type) {
  if (context->binding_count == context->binding_capacity) {
    size_t capacity =
        context->binding_capacity == 0 ? 16 : context->binding_capacity * 2;
    CGBinding* grown =
        realloc(context->bindings, capacity * sizeof(*context->bindings));

    if (grown == NULL) {
      context->failed = true;
      return false;
    }

    context->bindings = grown;
    context->binding_capacity = capacity;
  }

  context->bindings[context->binding_count++] =
      (CGBinding){.name = name, .is_param = is_param, .id = id, .type = type};

  return true;
}

// Innermost visible binding wins, which implements shadowing
static const CGBinding* scope_lookup(const CGContext* context,
                                     const char* name) {
  for (size_t i = context->binding_count; i > 0; i--) {
    if (strcmp(context->bindings[i - 1].name, name) == 0) {
      return &context->bindings[i - 1];
    }
  }

  return NULL;
}

// Like scope_lookup, but an unknown name is a generator failure
static const CGBinding* lookup_binding(CGContext* context, const char* name) {
  const CGBinding* binding = scope_lookup(context, name);
  if (binding == NULL) {
    context->failed = true;  // semantic analysis should have caught this
  }
  return binding;
}

static bool emit_var(CGContext* context, const char* opcode,
                     const CGBinding* binding) {
  return binding->is_param
             ? emit_line(context, "%s LF@%%%zu", opcode, binding->id)
             : emit_line(context, "%s LF@%s$%zu", opcode, binding->name,
                         binding->id);
}

// ---------
// Builtin functions
// ---------

static size_t find_builtin(const char* name) {
  for (size_t i = 0; i < sizeof(BUILTINS) / sizeof(BUILTINS[0]); i++) {
    if (strcmp(BUILTINS[i].name, name) == 0) {
      return i;
    }
  }
  return SIZE_MAX;
}

static const AstNode* find_function(const CGContext* context,
                                    const char* name) {
  for (const AstListItem* item = context->program->data.Program.body.first;
       item != NULL; item = item->next) {
    if (item->node->type == AST_NODE_FUNC_DEF &&
        strcmp(item->node->data.FuncDef.name, name) == 0) {
      return item->node;
    }
  }
  return NULL;
}

static bool is_relational(TokenType op) {
  return op == TOKEN_LT || op == TOKEN_LTE || op == TOKEN_GT ||
         op == TOKEN_GTE || op == TOKEN_EQ || op == TOKEN_NEQ;
}

static bool is_logical(TokenType op) {
  return op == TOKEN_AND || op == TOKEN_OR;
}

static DataType expr_type(const CGContext* context, const AstNode* node) {
  if (node == NULL) {
    return TYPE_UNIT;
  }
  if (node->data_type != TYPE_UNKNOWN) {
    return node->data_type;
  }

  switch (node->type) {
    case AST_NODE_IDENTIFIER: {
      const CGBinding* binding =
          scope_lookup(context, node->data.Identifier.name);

      return binding != NULL ? binding->type : TYPE_UNKNOWN;
    }
    case AST_NODE_UNARY_OP:
      if (node->data.UnaryOp.op == TOKEN_NOT) {
        return TYPE_BOOL;
      }
      return expr_type(context, node->data.UnaryOp.op_node);
    case AST_NODE_BINARY_OP: {
      if (is_relational(node->data.BinaryOp.op) ||
          is_logical(node->data.BinaryOp.op)) {
        return TYPE_BOOL;
      }

      DataType left = expr_type(context, node->data.BinaryOp.left_branch);
      DataType right = expr_type(context, node->data.BinaryOp.right_branch);

      return (left == TYPE_DOUBLE || right == TYPE_DOUBLE) ? TYPE_DOUBLE : left;
    }
    case AST_NODE_CALL: {
      size_t builtin = find_builtin(node->data.Call.func_name);

      if (builtin != SIZE_MAX) {
        return BUILTINS[builtin].return_type;
      }

      const AstNode* func = find_function(context, node->data.Call.func_name);
      return func != NULL ? func->data.FuncDef.return_type : TYPE_UNKNOWN;
    }
    default:
      return TYPE_UNKNOWN;
  }
}

// conversion int -> double
static bool convert_top(CGContext* context, DataType from, DataType to) {
  if (from == TYPE_INT && to == TYPE_DOUBLE) {
    return emit_line(context, "INT2FLOATS");
  }

  return true;
}

// ---------
// Expressions
// ---------

static bool gen_expr(CGContext* context, const AstNode* node);

static bool gen_identifier(CGContext* context, const AstNode* node) {
  const CGBinding* binding =
      lookup_binding(context, node->data.Identifier.name);
  return binding != NULL && emit_var(context, "PUSHS", binding);
}

static bool gen_unary(CGContext* context, const AstNode* node) {
  const AstNode* operand = node->data.UnaryOp.op_node;
  if (!gen_expr(context, operand)) {
    return false;
  }

  if (node->data.UnaryOp.op == TOKEN_PLUS) {
    return true;
  }
  if (node->data.UnaryOp.op == TOKEN_NOT) {
    return emit_line(context, "NOTS");
  }
  if (node->data.UnaryOp.op != TOKEN_MINUS) {
    context->failed = true;
    return false;
  }

  // multiply by -1
  bool is_double = expr_type(context, operand) == TYPE_DOUBLE;
  return emit_line(context, "PUSHS %s",
                   is_double ? "float@-0x1p+0" : "int@-1") &&
         emit_line(context, "MULS");
}

static bool gen_logical(CGContext* context, const AstNode* node) {
  const char* decisive =
      node->data.BinaryOp.op == TOKEN_AND ? "bool@false" : "bool@true";
  char short_label[LABEL_BUFFER_SIZE];
  char end_label[LABEL_BUFFER_SIZE];

  return make_label_name(context, short_label, "logic_short",
                         sizeof(short_label)) &&
         make_label_name(context, end_label, "logic_end", sizeof(end_label)) &&
         gen_expr(context, node->data.BinaryOp.left_branch) &&
         emit_line(context, "PUSHS %s", decisive) &&
         emit_line(context, "JUMPIFEQS %s", short_label) &&
         gen_expr(context, node->data.BinaryOp.right_branch) &&
         emit_jump(context, end_label) && emit_label(context, short_label) &&
         emit_line(context, "PUSHS %s", decisive) &&
         emit_label(context, end_label);
}

static bool gen_binary(CGContext* context, const AstNode* node) {
  if (is_logical(node->data.BinaryOp.op)) {
    return gen_logical(context, node);
  }

  const AstNode* left = node->data.BinaryOp.left_branch;
  const AstNode* right = node->data.BinaryOp.right_branch;

  DataType left_type = expr_type(context, left);
  DataType right_type = expr_type(context, right);

  // Mixed Int/Double operands: both are evaluated as Double
  DataType operand_type =
      (left_type == TYPE_DOUBLE || right_type == TYPE_DOUBLE) ? TYPE_DOUBLE
                                                              : left_type;

  // Left to right; each side converted right after it is pushed, so no
  // temporary is needed to reach the lower stack item
  if (!gen_expr(context, left) ||
      !convert_top(context, left_type, operand_type) ||
      !gen_expr(context, right) ||
      !convert_top(context, right_type, operand_type)) {
    return false;
  }

  switch (node->data.BinaryOp.op) {
    case TOKEN_PLUS:
      if (operand_type == TYPE_STRING) {
        // CONCAT has no stack variant.
        return emit_line(context, "POPS " TMP2) &&
               emit_line(context, "POPS " TMP1) &&
               emit_line(context, "CONCAT " TMP1 " " TMP1 " " TMP2) &&
               emit_line(context, "PUSHS " TMP1);
      }
      return emit_line(context, "ADDS");
    case TOKEN_MINUS:
      return emit_line(context, "SUBS");
    case TOKEN_MULTIPLY:
      return emit_line(context, "MULS");
    case TOKEN_DIVIDE:
      return emit_line(context, operand_type == TYPE_DOUBLE ? "DIVS" : "IDIVS");
    case TOKEN_LT:
      return emit_line(context, "LTS");
    case TOKEN_GT:
      return emit_line(context, "GTS");
    case TOKEN_EQ:
      return emit_line(context, "EQS");
    case TOKEN_NEQ:
      return emit_line(context, "EQS") && emit_line(context, "NOTS");
    case TOKEN_LTE:  // a <= b  <=>  !(a > b)
      return emit_line(context, "GTS") && emit_line(context, "NOTS");
    case TOKEN_GTE:  // a >= b  <=>  !(a < b)
      return emit_line(context, "LTS") && emit_line(context, "NOTS");
    default:
      context->failed = true;
      return false;
  }
}

static bool gen_builtin_call(CGContext* context, const AstNode* node,
                             BuiltinKind kind) {
  // Arguments are evaluated left to right onto the stack
  for (const AstListItem* arg = node->data.Call.args.first; arg != NULL;
       arg = arg->next) {
    if (!gen_expr(context, arg->node)) {
      return false;
    }
  }
  const AstNode* first_arg = node->data.Call.args.first != NULL
                                 ? node->data.Call.args.first->node
                                 : NULL;
  DataType arg_type = expr_type(context, first_arg);
  char label[LABEL_BUFFER_SIZE];

  switch (kind) {
    case BUILTIN_PRINT:
      if (arg_type == TYPE_UNIT) {  // () prints as "()", WRITE nil would not
        if (!emit_line(context, "POPS " DISCARD) ||
            !emit_line(context, "WRITE string@()")) {
          return false;
        }
      } else if (!emit_line(context, "POPS " TMP1) ||
                 !emit_owned(context, gen_print(TMP1))) {
        return false;
      }
      return emit_line(context, "PUSHS nil@nil");

    case BUILTIN_READ_LINE:
      // READ returns nil at EOF, readLine must return ""
      return emit_owned(context, gen_read_line(TMP1)) &&
             make_label_name(context, label, "readline_ok", sizeof(label)) &&
             emit_line(context, "JUMPIFNEQ %s " TMP1 " nil@nil", label) &&
             emit_line(context, "MOVE " TMP1 " string@") &&
             emit_label(context, label) && emit_line(context, "PUSHS " TMP1);

    case BUILTIN_READ_INT:
      context->uses_read_int = true;
      return emit_owned(context, gen_read_int_caller(TMP1)) &&
             emit_line(context, "PUSHS " TMP1);

    case BUILTIN_READ_DOUBLE:
      context->uses_read_double = true;
      return emit_owned(context, gen_read_double_caller(TMP1)) &&
             emit_line(context, "PUSHS " TMP1);

    case BUILTIN_READ_BOOL:
      context->uses_read_bool = true;
      return emit_owned(context, gen_read_bool_caller(TMP1)) &&
             emit_line(context, "PUSHS " TMP1);

    case BUILTIN_TO_STR:
      switch (arg_type) {
        case TYPE_BOOL:
          context->uses_bool_to_str = true;
          return emit_line(context, "POPS " TMP1) &&
                 emit_owned(context, gen_bool_to_str_caller(TMP1, TMP1)) &&
                 emit_line(context, "PUSHS " TMP1);
        case TYPE_INT:
          return emit_line(context, "INT2STRS");
        case TYPE_DOUBLE:
          return emit_line(context, "FLOAT2STRS");
        case TYPE_UNIT:
          return emit_line(context, "POPS " DISCARD) &&
                 emit_line(context, "PUSHS string@()");
        default:  // string is a string
          return true;
      }

    case BUILTIN_TO_INT:
      return convert_top(context, arg_type, TYPE_DOUBLE) &&
             emit_line(context, "FLOAT2INTS");

    case BUILTIN_STR_LENGTH:
      return emit_line(context, "POPS " TMP1) &&
             emit_owned(context, gen_str_length(TMP1, TMP1)) &&
             emit_line(context, "PUSHS " TMP1);

    case BUILTIN_SUB_STR:  // stack: value, start, end (top)
      context->uses_sub_str = true;
      return emit_line(context, "POPS " TMP3) &&
             emit_line(context, "POPS " TMP2) &&
             emit_line(context, "POPS " TMP1) &&
             emit_owned(context, gen_sub_str_caller(TMP1, TMP2, TMP3, TMP1)) &&
             emit_line(context, "PUSHS " TMP1);

    case BUILTIN_ORD:  // stack: value, index (top)
      context->uses_ord = true;
      return emit_line(context, "POPS " TMP2) &&
             emit_line(context, "POPS " TMP1) &&
             emit_owned(context, gen_ord_caller(TMP1, TMP2, TMP1)) &&
             emit_line(context, "PUSHS " TMP1);

    default:  // BUILTIN_CHR, the only kind left
      return emit_line(context, "INT2CHARS");
  }
}

static bool gen_call(CGContext* context, const AstNode* node) {
  const char* name = node->data.Call.func_name;
  size_t builtin = find_builtin(name);

  if (builtin != SIZE_MAX) {
    return gen_builtin_call(context, node, BUILTINS[builtin].kind);
  }

  const AstNode* func = find_function(context, name);
  if (func == NULL ||
      func->data.FuncDef.params.count != node->data.Call.args.count) {
    context->failed = true;
    return false;
  }

  // Evaluate all arguments onto the stack first. a nested call inside an
  // argument does its own CREATEFRAME, which would destroy our TF
  const AstListItem* param = func->data.FuncDef.params.first;
  for (const AstListItem* arg = node->data.Call.args.first; arg != NULL;
       arg = arg->next, param = param->next) {
    if (!gen_expr(context, arg->node) ||
        !convert_top(context, expr_type(context, arg->node),
                     param->node->data_type)) {
      return false;
    }
  }

  // Build the callee frame the last argument is on top of the stack
  size_t count = node->data.Call.args.count;
  if (!emit_line(context, "CREATEFRAME")) {
    return false;
  }
  for (size_t i = 0; i < count; i++) {
    if (!emit_line(context, "DEFVAR TF@%%%zu", i)) {
      return false;
    }
  }
  for (size_t i = count; i > 0; i--) {
    if (!emit_line(context, "POPS TF@%%%zu", i - 1)) {
      return false;
    }
  }

  // The callee pushes its result onto the stack
  return emit_line(context, "CALL func$%s", name);
}

static bool gen_expr(CGContext* context, const AstNode* node) {
  if (node == NULL) {
    context->failed = true;
    return false;
  }
  switch (node->type) {
    case AST_NODE_LITERAL:
      return gen_literal(context, node);
    case AST_NODE_IDENTIFIER:
      return gen_identifier(context, node);
    case AST_NODE_UNARY_OP:
      return gen_unary(context, node);
    case AST_NODE_BINARY_OP:
      return gen_binary(context, node);
    case AST_NODE_CALL:
      return gen_call(context, node);
    default:
      context->failed = true;
      return false;
  }
}

static bool is_expression(const AstNode* node) {
  switch (node->type) {
    case AST_NODE_LITERAL:
    case AST_NODE_IDENTIFIER:
    case AST_NODE_UNARY_OP:
    case AST_NODE_BINARY_OP:
    case AST_NODE_CALL:
      return true;
    default:
      return false;
  }
}

// ---------
// Statements
// ---------

static bool gen_statement(CGContext* context, const AstNode* node);

// Generates a block (or a one-line body) in its own scope
static bool gen_block(CGContext* context, const AstNode* node) {
  size_t scope_mark = context->binding_count;
  bool ok = true;

  if (node->type == AST_NODE_BLOCK) {
    for (const AstListItem* item = node->data.Block.branch_list.first;
         item != NULL && ok; item = item->next) {
      ok = gen_statement(context, item->node);
    }
  } else {
    ok = gen_statement(context, node);
  }

  context->binding_count = scope_mark;  // leave scope
  return ok;
}

static bool gen_var_decl(CGContext* context, const AstNode* node) {
  const AstNode* value = node->data.VarDecl.assign_branch;
  DataType value_type = expr_type(context, value);
  DataType var_type =
      node->data_type != TYPE_UNKNOWN ? node->data_type : value_type;

  // Value first: in `val x = x + 1` the right side still sees the outer x
  if (!gen_expr(context, value) ||
      !convert_top(context, value_type, var_type)) {
    return false;
  }

  size_t id = context->next_var_id++;
  if (!scope_bind(context, node->data.VarDecl.name, false, id, var_type)) {
    return false;
  }

  return emit_var(context, "POPS",
                  &context->bindings[context->binding_count - 1]);
}

static bool gen_assignment(CGContext* context, const AstNode* node) {
  const CGBinding* found =
      lookup_binding(context, node->data.Assignment.dest_name);
  if (found == NULL) {
    return false;
  }

  CGBinding target = *found;  // copy, the bindings array may be reallocated
  const AstNode* value = node->data.Assignment.right_expr;
  return gen_expr(context, value) &&
         convert_top(context, expr_type(context, value), target.type) &&
         emit_var(context, "POPS", &target);
}

// Pushes the condition and jumps to label when it is false
static bool gen_jump_if_false(CGContext* context, const AstNode* condition,
                              const char* label) {
  return gen_expr(context, condition) &&
         emit_line(context, "PUSHS bool@false") &&
         emit_line(context, "JUMPIFEQS %s", label);
}

static bool gen_if(CGContext* context, const AstNode* node) {
  char else_label[LABEL_BUFFER_SIZE];
  char end_label[LABEL_BUFFER_SIZE];

  if (!make_label_name(context, else_label, "else", sizeof(else_label)) ||
      !make_label_name(context, end_label, "endif", sizeof(end_label))) {
    return false;
  }

  if (!gen_jump_if_false(context, node->data.IfStmt.condition, else_label) ||
      !gen_block(context, node->data.IfStmt.if_branch) ||
      !emit_jump(context, end_label) || !emit_label(context, else_label)) {
    return false;
  }
  // else is optional only with BOOLTHEN
  if (node->data.IfStmt.else_branch != NULL &&
      !gen_block(context, node->data.IfStmt.else_branch)) {
    return false;
  }
  return emit_label(context, end_label);
}

static bool gen_while(CGContext* context, const AstNode* node) {
  char start_label[LABEL_BUFFER_SIZE];
  char end_label[LABEL_BUFFER_SIZE];

  if (!make_label_name(context, start_label, "while", sizeof(start_label)) ||
      !make_label_name(context, end_label, "endwhile", sizeof(end_label))) {
    return false;
  }

  return emit_label(context, start_label) &&
         gen_jump_if_false(context, node->data.WhileStmt.condition,
                           end_label) &&
         gen_block(context, node->data.WhileStmt.body) &&
         emit_jump(context, start_label) && emit_label(context, end_label);
}

static bool gen_return_value(CGContext* context, const AstNode* expr) {
  DataType return_type = context->current_func->data.FuncDef.return_type;

  if (expr == NULL) {
    if (!emit_line(context, "PUSHS nil@nil")) {
      return false;
    }
  } else {
    if (!gen_expr(context, expr)) {
      return false;
    }
    if (return_type == TYPE_UNIT) {
      if (!emit_line(context, "POPS " DISCARD) ||
          !emit_line(context, "PUSHS nil@nil")) {
        return false;
      }
    } else if (!convert_top(context, expr_type(context, expr), return_type)) {
      return false;
    }
  }
  return emit_line(context, "POPFRAME") && emit_line(context, "RETURN");
}

static bool gen_statement(CGContext* context, const AstNode* node) {
  switch (node->type) {
    case AST_NODE_VAR_DECL:
      return gen_var_decl(context, node);
    case AST_NODE_ASSIGNMENT:
      return gen_assignment(context, node);
    case AST_NODE_IF:
      return gen_if(context, node);
    case AST_NODE_WHILE:
      return gen_while(context, node);
    case AST_NODE_RETURN:
      return gen_return_value(context, node->data.ReturnStmt.expr);
    case AST_NODE_BLOCK:
      return gen_block(context, node);
    default:
      if (is_expression(node)) {
        // throw away the result of an expression statement, but still evaluate
        // it
        return gen_expr(context, node) && emit_line(context, "POPS " DISCARD);
      }
      context->failed = true;
      return false;
  }
}

// ---------
// Funcs
// ---------

/**
 * @brief DEFVAR for every local of a function, at its start
 * A DEFVAR inside a loop would run repeatedly -> interpreter error
 * Walks VarDecls in exactly the order gen_statement visits them, so the k-th
 * declaration here gets the same id as in gen_var_decl
 */
static bool declare_locals(CGContext* context, const AstNode* node,
                           size_t* counter) {
  if (node == NULL) {
    return true;
  }

  switch (node->type) {
    case AST_NODE_BLOCK:
      for (const AstListItem* item = node->data.Block.branch_list.first;
           item != NULL; item = item->next) {
        if (!declare_locals(context, item->node, counter)) {
          return false;
        }
      }
      return true;
    case AST_NODE_IF:
      return declare_locals(context, node->data.IfStmt.if_branch, counter) &&
             declare_locals(context, node->data.IfStmt.else_branch, counter);
    case AST_NODE_WHILE:
      return declare_locals(context, node->data.WhileStmt.body, counter);
    case AST_NODE_VAR_DECL:
      return emit_line(context, "DEFVAR LF@%s$%zu", node->data.VarDecl.name,
                       (*counter)++);
    default:
      return true;
  }
}

static bool gen_function(CGContext* context, const AstNode* func) {
  const AstNode* body = func->data.FuncDef.body;
  context->current_func = func;
  context->next_var_id = 0;
  context->binding_count = 0;

  // Prologue: TF prepared by the caller becomes LF
  if (!emit_line(context, "%s", "") ||
      !emit_line(context, "# function %s", func->data.FuncDef.name) ||
      !emit_line(context, "LABEL func$%s", func->data.FuncDef.name) ||
      !emit_line(context, "PUSHFRAME") || !emit_defvar(context, TMP1) ||
      !emit_defvar(context, TMP2) || !emit_defvar(context, TMP3)) {
    return false;
  }

  size_t counter = 0;
  if (!declare_locals(context, body, &counter)) {
    return false;
  }

  // Parameters were created by the caller as TF@%0, TF@%1 ...
  size_t index = 0;
  for (const AstListItem* param = func->data.FuncDef.params.first;
       param != NULL; param = param->next, index++) {
    if (!scope_bind(context, param->node->data.Param.name, true, index,
                    param->node->data_type)) {
      return false;
    }
  }

  // Body. The last statement, if it is an expression, is the result
  if (body == NULL) {
    context->failed = true;
    return false;
  }
  if (body->type == AST_NODE_BLOCK) {
    for (const AstListItem* item = body->data.Block.branch_list.first;
         item != NULL; item = item->next) {
      bool ok = (item->next == NULL && is_expression(item->node))
                    ? gen_return_value(context, item->node)
                    : gen_statement(context, item->node);
      if (!ok) {
        return false;
      }
    }
  } else if (is_expression(body)) {  // def f(x: Int) = x + 1
    if (!gen_return_value(context, body)) {
      return false;
    }
  } else if (!gen_statement(context, body)) {
    return false;
  }

  // Epilogue, reached when the body ends without return -> ()
  return gen_return_value(context, NULL);
}

// ---------
// Program
// ---------

static bool gen_builtin_routines(CGContext* context) {
  if (context->uses_read_int && !emit_owned(context, gen_read_int())) {
    return false;
  }
  if (context->uses_read_double && !emit_owned(context, gen_read_double())) {
    return false;
  }
  if (context->uses_sub_str && !emit_owned(context, gen_sub_str())) {
    return false;
  }
  if (context->uses_ord && !emit_owned(context, gen_ord())) {
    return false;
  }
  if (context->uses_read_bool && !emit_owned(context, gen_read_bool())) {
    return false;
  }
  if (context->uses_bool_to_str && !emit_owned(context, gen_bool_to_str())) {
    return false;
  }

  return true;
}

static bool gen_program(CGContext* context, const AstNode* program) {
  const AstNode* main_func = NULL;

  for (const AstListItem* item = program->data.Program.body.first; item != NULL;
       item = item->next) {
    if (item->node->type == AST_NODE_FUNC_DEF &&
        item->node->data.FuncDef.is_main) {
      main_func = item->node;
    }
  }

  if (main_func == NULL) {
    context->failed = true;  // semantic error 3, must not reach codegen
    return false;
  }

  // Entry: call main with an empty frame, then stop before function bodies
  if (!emit_defvar(context, DISCARD) || !emit_line(context, "CREATEFRAME") ||
      !emit_line(context, "CALL func$%s", main_func->data.FuncDef.name) ||
      !emit_line(context, "EXIT int@0")) {
    return false;
  }

  for (const AstListItem* item = program->data.Program.body.first; item != NULL;
       item = item->next) {
    if (item->node->type == AST_NODE_FUNC_DEF &&
        !gen_function(context, item->node)) {
      return false;
    }
  }

  return emit_line(context, "%s", "") && gen_builtin_routines(context);
}

bool cgen_generate(const Ast* ast, FILE* output) {
  if (ast == NULL || output == NULL) {
    return false;
  }

  CGContext context = {.output = output};

  if (!emit_line(&context, ".IFJcode26")) {
    return false;
  }

  if (ast->root != NULL) {
    if (ast->root->type != AST_NODE_PROGRAM) {
      return false;
    }

    context.program = ast->root;
    gen_program(&context, ast->root);
  }

  free(context.bindings);
  return !context.failed && fflush(output) == 0;
}
