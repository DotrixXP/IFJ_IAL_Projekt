// prcedence_analysis.c
// IFJ_IAL_compiler, 9.11.2026
// Authors: Ondrej Absolon (xabsolo00)
// Standard: C99
// Module for parsing expressions and determining the precedence of their
// operations

#include <stdbool.h>

#include "parser_private.h"
#include "types.h"

typedef enum { GT, LT, EQ, ERR } Precedence;

#define PREC_TABLE_SIZE 15

const Precedence PREC_TABLE[PREC_TABLE_SIZE][PREC_TABLE_SIZE] = {
    {LT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, LT, GT, LT, GT},
    {LT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, LT, GT, LT, GT},
    {LT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, LT, GT, LT, GT},
    {LT, LT, LT, GT, GT, GT, GT, GT, GT, GT, GT, LT, GT, LT, GT},
    {LT, LT, LT, GT, GT, GT, GT, GT, GT, GT, GT, LT, GT, LT, GT},
    {LT, LT, LT, LT, LT, ERR, ERR, ERR, ERR, GT, GT, LT, GT, LT, GT},
    {LT, LT, LT, LT, LT, ERR, ERR, ERR, ERR, GT, GT, LT, GT, LT, GT},
    {LT, LT, LT, LT, LT, ERR, ERR, ERR, ERR, GT, GT, LT, GT, LT, GT},
    {LT, LT, LT, LT, LT, ERR, ERR, ERR, ERR, GT, GT, LT, GT, LT, GT},
    {LT, LT, LT, LT, LT, LT, LT, LT, LT, ERR, ERR, LT, GT, LT, GT},
    {LT, LT, LT, LT, LT, LT, LT, LT, LT, ERR, ERR, LT, GT, LT, GT},
    {LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, EQ, LT, ERR},
    {ERR, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, ERR, GT, ERR, GT},
    {ERR, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, ERR, GT, ERR, GT},
    {LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, ERR, LT, ERR}};

typedef enum {
  GENERIC_TOKEN,
  NONTERMINAL,
  STRINGBOUNDARY,
  UNARY_MINUS,
  PROCESSED_MARKER,
  IDENTIFIER
} ExpressionTokenType;

typedef struct {
  ExpressionTokenType type;
  union {
    TokenType symbol;  // symbol specifier for GENERIC_TOKEN
    Token id;  // for IDENTIFIER //unlike with GENERIC_TOKEN where we only need
               // to know the operator type for example, here we need the actual
               // variable
    // other types dont need values
  } value;
} ExpressionToken;

/**
 * @brief list of expression tokens in the order that they appear on the
 * precedence table
 */
const ExpressionToken TABLE_ORDER[PREC_TABLE_SIZE] = {
    {.type = UNARY_MINUS},
    {.type = GENERIC_TOKEN, .value.symbol = TOKEN_MULTIPLY},
    {.type = GENERIC_TOKEN, .value.symbol = TOKEN_DIVIDE},
    {.type = GENERIC_TOKEN, .value.symbol = TOKEN_PLUS},
    {.type = GENERIC_TOKEN, .value.symbol = TOKEN_MINUS},
    {.type = GENERIC_TOKEN, .value.symbol = TOKEN_LT},
    {.type = GENERIC_TOKEN, .value.symbol = TOKEN_LTE},
    {.type = GENERIC_TOKEN, .value.symbol = TOKEN_GT},
    {.type = GENERIC_TOKEN, .value.symbol = TOKEN_GTE},
    {.type = GENERIC_TOKEN, .value.symbol = TOKEN_EQ},
    {.type = GENERIC_TOKEN, .value.symbol = TOKEN_NEQ},
    {.type = GENERIC_TOKEN, .value.symbol = TOKEN_LPAREN},
    {.type = GENERIC_TOKEN, .value.symbol = TOKEN_RPAREN},
    {.type = IDENTIFIER},
    {.type = STRINGBOUNDARY}};

/**
 * @brief helper function to determine whether two expression tokens are of the
 * same type (used for checking rules and looking up precedence in the table)
 * @return returns true if they are of the same type
 */
bool cmp_expression_tokens(ExpressionToken token1, ExpressionToken token2) {
  if (token1.type == token2.type) {
    if (token1.type == GENERIC_TOKEN) {
      if (token1.value.symbol == token2.value.symbol)
        return true;
      else
        return false;
    } else
      return true;
  } else
    return false;
}
/**
 * @brief function for finding precedence of input and stack top tokens
 * @param input_token new token read from the input
 * @param top_token the token at the top of the stack
 * @return returns the precedence based on the table
 */
Precedence table_lookup(ExpressionToken input_token,
                        ExpressionToken top_token) {
  size_t input_table_idx = -1;
  size_t top_table_idx = -1;
  for (int i = 0; i < PREC_TABLE_SIZE; i++) {
    ExpressionToken table_item = TABLE_ORDER[i];
    if (cmp_expression_tokens(table_item, input_token)) {
      input_table_idx = i;
    }
    if (cmp_expression_tokens(table_item, top_token)) {
      top_table_idx = i;
    }
  }
  if (input_table_idx == -1 || top_table_idx == -1) return ERR;

  return PREC_TABLE[top_table_idx][input_table_idx];
}

typedef struct {
  ExpressionToken token;
  PushdownStackItem* prev;
  PushdownStackItem* next;
} PushdownStackItem;

typedef struct {
  PushdownStackItem* top;
} PushdownStack;

typedef struct {
  ExpressionToken token;
  PushdownStackItem* prev;
  PushdownStackItem* next;
} PushdownStackItem;

/**
 * @brief function for adding a token on the top of the PushdownStack
 * @param token token to add on top of the stack
 * @param stack the stack to add it onto
 * @return returns false if malloc failed
 */
bool pushdown_stack_add(ExpressionToken token, PushdownStack* stack) {
  PushdownStackItem* new_item = malloc(sizeof(PushdownStackItem));
  if (new_item == NULL) return false;

  if (stack->top == NULL)
    stack->top = new_item;
  else {
    new_item->prev = stack->top;
    stack->top->next = new_item;
    stack->top = new_item;
  }
}

/**
 * @brief removes the element at the top of the stack
 * @param stack stack to remove it from
 */
void pushdown_stack_pop(PushdownStack* stack) {
  PushdownStackItem* new_top = stack->top->prev;
  free(stack->top);
  stack->top = new_top;
}

/**
 * @brief function for freeing the PushdownStack
 * @param stack the stack to free
 */
void pushdown_stack_free(PushdownStack* stack) {
  PushdownStackItem* item = stack->top;
  while (item != NULL) {
    PushdownStackItem* prev_item = item->prev;
    free(item);
    item = prev_item;
  }
}

#define MAX_TOKENS_IN_A_RULE 3
typedef struct {
  size_t token_cnt;
  ExpressionToken tokens[MAX_TOKENS_IN_A_RULE];
} Rule;

const Rule RULES[13] = {
    {.token_cnt = 1, {{.type = IDENTIFIER}}},  // 1.  E->i
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .value = TOKEN_PLUS},
      {.type = NONTERMINAL}}},  // 2.  E->E+E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .value = TOKEN_MINUS},
      {.type = NONTERMINAL}}},  // 3.  E->E-E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .value = TOKEN_MULTIPLY},
      {.type = NONTERMINAL}}},  // 4.  E->E*E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .value = TOKEN_DIVIDE},
      {.type = NONTERMINAL}}},  // 5. E->E/E
    {.token_cnt = 3,
     {{.type = GENERIC_TOKEN, .value = TOKEN_LPAREN},
      {.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .value = TOKEN_RPAREN}}},  // 6.  E->(E)
    {.token_cnt = 2,
     {{.type = UNARY_MINUS}, {.type = NONTERMINAL}}},  // 7.  E->-tE
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .value = TOKEN_LT},
      {.type = NONTERMINAL}}},  // 8.  E->E<E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .value = TOKEN_LTE},
      {.type = NONTERMINAL}}},  // 9.  E->E<=E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .value = TOKEN_GT},
      {.type = NONTERMINAL}}},  // 10. E->E>E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .value = TOKEN_GTE},
      {.type = NONTERMINAL}}},  // 11. E->E>=E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .value = TOKEN_EQ},
      {.type = NONTERMINAL}}},  // 12. E->E==E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .value = TOKEN_NEQ},
      {.type = NONTERMINAL}}},  // 13. E->E!=E
};

/**
 * @brief performs a shift operation -> marks a lower priority terminal as
 * "processed" and prepares the PushdownStack for awaiting further input
 * @param stack the PushdownStack on which to perform the shift operation
 */
void shift(PushdownStack* stack) {}

/**
 * @brief performs a reduce operation -> reduces a combination of (non)terminals
 * into a nonterminal based on preset rules
 * @param stack the PushdownStack on which to perform the reduce operation
 * @return returns the index of the rule used to create a nonterminal
 */
int reduce(PushdownStack* stack) {}

AstNode* precedence_analysis(Parser* parser) { return NULL; }
