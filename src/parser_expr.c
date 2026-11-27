// parser_expr.c
// IFJ_IAL_compiler, 9.11.2026
// Authors: Ondrej Absolon (xabsolo00)
// Standard: C99
// Expression parsing by determining the precedence of their
// operations based on precedence analysis

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "error_handler.h"
#include "parser_private.h"
#include "types.h"

typedef enum { GT, LT, EQ, ERR } Precedence;

#define PREC_TABLE_SIZE 18

static const Precedence PREC_TABLE[PREC_TABLE_SIZE][PREC_TABLE_SIZE] = {
    {LT, LT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, LT, GT, LT, GT},
    {LT, LT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, LT, GT, LT, GT},
    {LT, LT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, LT, GT, LT, GT},
    {LT, LT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, LT, GT, LT, GT},
    {LT, LT, LT, LT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, LT, GT, LT, GT},
    {LT, LT, LT, LT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, LT, GT, LT, GT},
    {LT, LT, LT, LT, LT, LT, ERR, ERR, ERR, ERR, GT, GT, GT, GT, LT, GT, LT,
     GT},
    {LT, LT, LT, LT, LT, LT, ERR, ERR, ERR, ERR, GT, GT, GT, GT, LT, GT, LT,
     GT},
    {LT, LT, LT, LT, LT, LT, ERR, ERR, ERR, ERR, GT, GT, GT, GT, LT, GT, LT,
     GT},
    {LT, LT, LT, LT, LT, LT, ERR, ERR, ERR, ERR, GT, GT, GT, GT, LT, GT, LT,
     GT},
    {LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, ERR, ERR, GT, GT, LT, GT, LT, GT},
    {LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, ERR, ERR, GT, GT, LT, GT, LT, GT},
    {LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, GT, GT, LT, GT, LT, GT},
    {LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, GT, LT, GT, LT, GT},
    {LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, EQ, LT, ERR},
    {ERR, ERR, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, ERR, GT, ERR,
     GT},
    {ERR, ERR, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, GT, ERR, GT, ERR,
     GT},
    {LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, LT, ERR, LT, ERR}};

typedef enum {
  GENERIC_TOKEN,  // operators, parentheses,...
  NONTERMINAL,
  STRINGBOUNDARY,
  UNARY_MINUS,
  PROCESSED_MARKER,
  IDENTIFIER
} ExpressionTokenType;

typedef struct {
  ExpressionTokenType type;
  Token token;  // unused for ExpressionTokens of types that are only for
                // internal representation (eg.: NONTERMINAL, PROCESSED_MARKER,
                // STRING_BOUNDARY)
} ExpressionToken;

#if defined(__GNUC__) || defined(__clang__)
__attribute__((noreturn))
#endif
/**
 * @brief for general syntax errors
 * @param tkn token used to get the location where the error stems from
 * @param msg string describing the cause of the error
 */
static void expression_error(Token tkn, const char* msg) {
  char buff[512];
  snprintf(buff, sizeof(buff), "%lu:%lu: %s", (unsigned long)tkn.line,
           (unsigned long)tkn.horizontal_pos, msg);
  error_exit(ERR_SYNTAX, buff);
}

/**
 * @brief Gets a readable name of the type of an ExpressionToken
 * @param tkn the token to get the type name of
 * @return static string with the ExpressionToken type
 */
static const char* expr_token_type_to_str(ExpressionToken tkn) {
  if (tkn.type == GENERIC_TOKEN) {
    return token_type_to_str(tkn.token.type);
  } else {
    switch (tkn.type) {
      case NONTERMINAL:
        return "[internal type: nonterminal]";
      case STRINGBOUNDARY:
        return "[internal type: edge of expression]";
      case UNARY_MINUS:
        return "unary minus";
      case PROCESSED_MARKER:
        return "[internal type: processed marker]";
      case IDENTIFIER:
        return "identifier/literal";
      default:
        return "unknown";
    }
  }
}

#if defined(__GNUC__) || defined(__clang__)
__attribute__((noreturn))
#endif
/**
 * @brief for errors regarding the comparison of two expression tokens
 * @param msg_pt1 first part of the message, a prefix
 * @param tkn1 first token whichs comparison lead to an error
 * @param msg_pt2 infix inbetween the tokens
 * @param tkn2 second token whichs comparison lead to an error
 */
static void cmp_error(const char* msg_pt1, ExpressionToken tkn1,
                      const char* msg_pt2, ExpressionToken tkn2) {
  char buff[512];
  snprintf(buff, sizeof(buff), "%lu:%lu: %s %s %s %s",
           (unsigned long)tkn2.token.line,
           (unsigned long)tkn2.token.horizontal_pos, msg_pt1,
           expr_token_type_to_str(tkn1), msg_pt2, expr_token_type_to_str(tkn2));
  error_exit(ERR_SYNTAX, buff);
}

/**
 * @brief list of expression tokens in the order that they appear on the
 * precedence table
 */
static const ExpressionToken TABLE_ORDER[PREC_TABLE_SIZE] = {
    {.type = GENERIC_TOKEN, .token.type = TOKEN_NOT},
    {.type = UNARY_MINUS},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_MULTIPLY},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_DIVIDE},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_PLUS},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_MINUS},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_LT},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_LTE},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_GT},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_GTE},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_EQ},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_NEQ},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_AND},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_OR},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_LPAREN},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_RPAREN},
    {.type = IDENTIFIER},
    {.type = STRINGBOUNDARY}};

/**
 * @brief helper function to determine whether two expression tokens are of
 * the same type (used for checking rules and looking up precedence in the
 * table)
 * @return returns true if they are of the same type
 */
static bool cmp_expression_tokens(ExpressionToken token1,
                                  ExpressionToken token2) {
  if (token1.type == token2.type) {
    if (token1.type == GENERIC_TOKEN) {
      if (token1.token.type == token2.token.type) {
        return true;
      } else {
        return false;
      }

    } else {
      return true;
    }
  } else {
    return false;
  }
}
/**
 * @brief function for finding precedence of input and stack top tokens
 * @param input_token new token read from the input
 * @param top_token the token at the top of the stack
 * @return returns the precedence based on the table
 */
static Precedence table_lookup(ExpressionToken input_token,
                               ExpressionToken top_token) {
  int input_table_idx = -1;
  int top_table_idx = -1;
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

#define MAX_TOKENS_IN_A_RULE 3
typedef struct {
  size_t token_cnt;
  ExpressionToken tokens[MAX_TOKENS_IN_A_RULE];
} Rule;

#define RULE_CNT 16
static const Rule RULES[RULE_CNT] = {
    {.token_cnt = 1, {{.type = IDENTIFIER}}},  // 1.  E->i
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .token.type = TOKEN_PLUS},
      {.type = NONTERMINAL}}},  // 2.  E->E+E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .token.type = TOKEN_MINUS},
      {.type = NONTERMINAL}}},  // 3.  E->E-E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .token.type = TOKEN_MULTIPLY},
      {.type = NONTERMINAL}}},  // 4.  E->E*E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .token.type = TOKEN_DIVIDE},
      {.type = NONTERMINAL}}},  // 5. E->E/E
    {.token_cnt = 3,
     {{.type = GENERIC_TOKEN, .token.type = TOKEN_LPAREN},
      {.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .token.type = TOKEN_RPAREN}}},  // 6.  E->(E)
    {.token_cnt = 2,
     {{.type = UNARY_MINUS}, {.type = NONTERMINAL}}},  // 7.  E->-tE
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .token.type = TOKEN_LT},
      {.type = NONTERMINAL}}},  // 8.  E->E<E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .token.type = TOKEN_LTE},
      {.type = NONTERMINAL}}},  // 9.  E->E<=E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .token.type = TOKEN_GT},
      {.type = NONTERMINAL}}},  // 10. E->E>E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .token.type = TOKEN_GTE},
      {.type = NONTERMINAL}}},  // 11. E->E>=E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .token.type = TOKEN_EQ},
      {.type = NONTERMINAL}}},  // 12. E->E==E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .token.type = TOKEN_NEQ},
      {.type = NONTERMINAL}}},  // 13. E->E!=E
    {.token_cnt = 2,
     {{.type = GENERIC_TOKEN, .token.type = TOKEN_NOT},
      {.type = NONTERMINAL}}},  // 14. E->!E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .token.type = TOKEN_AND},
      {.type = NONTERMINAL}}},  // 15. E->E&&E
    {.token_cnt = 3,
     {{.type = NONTERMINAL},
      {.type = GENERIC_TOKEN, .token.type = TOKEN_OR},
      {.type = NONTERMINAL}}},  // 16. E->E||E
};

typedef struct PushdownItem PushdownItem;

struct PushdownItem {
  ExpressionToken item;
  PushdownItem* prev;
  PushdownItem* next;
};

typedef struct {
  PushdownItem* top;
} PushdownStack;

/**
 * @brief adds an token on top of the PushdownStack
 * @param token the token to add there
 * @param stack the stack to add it onto
 */
static void pushdown_stack_push(ExpressionToken token, PushdownStack* stack) {
  PushdownItem* new_item = malloc(sizeof(PushdownItem));
  if (new_item == NULL)
    error_exit(ERR_COMPILER_INTERNAL,
               "parser_expr.c->pushdown_stack_push(): failed to "
               "allocate memory for new ordered expression stack item.");
  new_item->item = token;

  new_item->next = NULL;
  new_item->prev = stack->top;
  if (stack->top != NULL) stack->top->next = new_item;
  stack->top = new_item;
}

/**
 * @brief pop function for the PushdownStack
 * @param stack the stack to pop
 */
static void pushdown_stack_pop(PushdownStack* stack) {
  if (stack->top == NULL) return;

  PushdownItem* new_top = stack->top->prev;
  if (new_top != NULL) new_top->next = NULL;

  free(stack->top);
  stack->top = new_top;
}

/**
 * @brief free function for the PushdownStack
 * @param stack the stack to free
 */
static void pushdown_stack_free(PushdownStack* stack) {
  while (stack->top != NULL) pushdown_stack_pop(stack);
}

/**
 * @brief replaces contents of the pushdownstack (up to the PROCESSED_MARK)
 * with a NONTERMINAL
 * @param stack the stack to set the NONTERMINAL on
 * @param rule_idx index of the rule (from RULES) to set a NONTERMINAL by
 * @param tkn Token struct containing only horizontal_pos and line so that the
 * NONTERMINAL can be given a position for error handling
 */
static void pushdown_stack_set_nonterminal(
    PushdownStack* stack, size_t rule_idx,
    Token tkn_for_nonterminal_postition) {
  if (rule_idx >= RULE_CNT)
    error_exit(ERR_COMPILER_INTERNAL,
               "parser_expr.c->pushdown_stack_set_nonterminal(): rule idx out "
               "of bounds of RULE array.");
  Rule rule = RULES[rule_idx];

  // remove elements that were merged into the nonterminal + the proc mark
  for (size_t i = 0; i < rule.token_cnt + 1; i++) {
    pushdown_stack_pop(stack);
  }

  // add new NONTERMINAL item to replace them
  ExpressionToken tkn_nonterminal = {
      .type = NONTERMINAL,
      .token = {.horizontal_pos = tkn_for_nonterminal_postition.horizontal_pos,
                .line = tkn_for_nonterminal_postition.line}};
  pushdown_stack_push(tkn_nonterminal, stack);
}

typedef struct OrderedExpressionItem OrderedExpressionItem;
struct OrderedExpressionItem {
  AstNode* node;
  OrderedExpressionItem* prev;
};

typedef struct {
  OrderedExpressionItem* top;
} OrderedExpressionStack;

/**
 * @brief push function for OrderedExpressionStack
 * @param node AstNode containing either an identifier/literal or an operation
 * to push on the stack
 * @param stack the stack to push it to
 */
static void orderedexpression_stack_push(AstNode* node,
                                         OrderedExpressionStack* stack) {
  OrderedExpressionItem* new_item = malloc(sizeof(OrderedExpressionItem));
  if (new_item == NULL)
    error_exit(ERR_COMPILER_INTERNAL,
               "parser_expr.c->orderedexpression_stack_push(): failed to "
               "allocate memory for new ordered expression stack item.");
  new_item->node = node;

  new_item->prev = stack->top;
  stack->top = new_item;
}

/**
 * @brief pop function for the OrderedExpressionStack
 * @param stack the stack to pop
 */
static void orderedexpression_stack_pop(OrderedExpressionStack* stack) {
  OrderedExpressionItem* new_top = stack->top->prev;
  free(stack->top);
  stack->top = new_top;
}

/**
 * @brief free function for the OrderedExpressionStack
 * @param stack the stack to free
 */
static void orderedexpression_stack_free(OrderedExpressionStack* stack) {
  while (stack->top != NULL) orderedexpression_stack_pop(stack);
}

/**
 * @brief gets the terminal that is the closest to the top of its stack
 * @param stack the PushdownStack to get it from
 * @return returns the PushdownStack item with the terminal
 */
static PushdownItem* get_top_terminal(PushdownStack* stack) {
  PushdownItem* top_item = stack->top;
  while (top_item != NULL && top_item->item.type == NONTERMINAL) {
    top_item = top_item->prev;
  }
  return top_item;
}

/**
 * @brief performs a shift operation -> marks topmost terminal as
 * "processed" (by adding a PROCESSED_MARKER ExpressionToken after it) and
 * prepares the PushdownStack for awaiting further input
 * @param stack the PushdownStack on which to perform the shift operation
 * processed
 */
static void shift(PushdownStack* stack) {
  PushdownItem* top_terminal = get_top_terminal(stack);

  PushdownItem* prcsd_mrkr = malloc(sizeof(PushdownItem));
  if (prcsd_mrkr == NULL)
    error_exit(ERR_COMPILER_INTERNAL,
               "parser_expr.c->shift(): failed to allocate memory for "
               "PROCESSED_MARKER.");

  ExpressionToken tkn = {.type = PROCESSED_MARKER};
  prcsd_mrkr->item = tkn;

  prcsd_mrkr->prev = top_terminal;
  prcsd_mrkr->next = top_terminal->next;

  if (prcsd_mrkr->next != NULL) {
    prcsd_mrkr->next->prev = prcsd_mrkr;
  } else {
    stack->top = prcsd_mrkr;
  }

  top_terminal->next = prcsd_mrkr;
}

/**
 * @brief function to get the index of the rule that can be used to reduce the
 * top (non)terminals into a nonterminal
 * @param stack the stack for which to get the rule
 * @return returns the index of the rule, or -1 if it couldnt be found.
 */
static int get_rule(PushdownStack* stack) {
  // get token count
  PushdownItem* itm = stack->top;
  size_t tkn_cnt = 0;
  while (itm != NULL && itm->item.type != PROCESSED_MARKER) {
    tkn_cnt++;
    itm = itm->prev;
  }
  if (itm == NULL) return -1;

  // match to rule
  for (int i = 0; i < RULE_CNT; i++) {
    Rule rule = RULES[i];
    if (tkn_cnt != rule.token_cnt) continue;
    PushdownItem* item_to_cmp = stack->top;
    bool failed_to_match = false;
    for (int l = tkn_cnt; l > 0; l--) {
      if (rule.tokens[l - 1].type != item_to_cmp->item.type) {
        failed_to_match = true;
        break;
      }
      if (rule.tokens[l - 1].type == GENERIC_TOKEN) {
        if (rule.tokens[l - 1].token.type != item_to_cmp->item.token.type) {
          failed_to_match = true;
          break;
        }
      }
      item_to_cmp = item_to_cmp->prev;
    }
    if (!failed_to_match) return i;
  }

  return -1;
}

/**
 * @brief performs a reduce operation -> reduces a combination of
 * (non)terminals into a nonterminal based on preset rules. Based on those
 * rules, also adds an item (identifier,operator,..) into the expression stack
 * as an AstNode
 * @param pushdown_stack the PushdownStack on which to perform the reduce
 * operation
 * @param expr_stack the OrderedExpressionStack onto which the identifiers and
 * operators of the expression are added in reverse polish order
 * @param ast Ast structure to create AstNodes from the pushdownstack tokens
 * and add them onto the ordered expression stack
 */
static void reduce(PushdownStack* pushdown_stack,
                   OrderedExpressionStack* expr_stack, Ast* ast) {
  // get rule
  int rule_idx = get_rule(pushdown_stack);

  PushdownItem* top_item = pushdown_stack->top;
  Token tkn_for_nonterminal_postition;
  // add to ordered expression stack
  AstNode* node;
  switch (rule_idx) {
    case -1:  // couldnt match to rule
      expression_error(
          top_item->item.token,
          "error in expression structure -> "
          "couldn't find a rule to reduce the items on the pushdown "
          "stack into a nonterminal.");
      break;
    case 0:  // 1.  E->i
      tkn_for_nonterminal_postition =
          (Token){.horizontal_pos = top_item->item.token.horizontal_pos,
                  .line = top_item->item.token.line};
      switch (top_item->item.token.type) {
        case TOKEN_LIT_DOUBLE:
          node = ast_create_literal(ast, &top_item->item.token, TYPE_DOUBLE);
          break;
        case TOKEN_LIT_INT:
          node = ast_create_literal(ast, &top_item->item.token, TYPE_INT);
          break;
        case TOKEN_LIT_STRING:
          node = ast_create_literal(ast, &top_item->item.token, TYPE_STRING);
          break;
        case TOKEN_KW_FALSE:
        case TOKEN_KW_TRUE:
          node = ast_create_literal(ast, &top_item->item.token, TYPE_BOOL);
          break;
        default:
          node =
              ast_create_identifier(ast, &top_item->item.token, TYPE_UNKNOWN);
          break;
      }
      token_free(&top_item->item.token);

      if (node == NULL)
        error_exit(ERR_COMPILER_INTERNAL,
                   "parser_expr.c->reduce(): failed to create a node for "
                   "identifier in E->i reduce rule.");
      orderedexpression_stack_push(node, expr_stack);
      break;
    case 5:  // 6.  E->(E)
      // the expression inside the parentheses is already going to be on the
      // OrderedExpressionStack, so just need to reduce the parentheses into a
      // single nonterminal and free the tokens of the parentheses.

      // give the new nonterminal the position of the LPAREN
      tkn_for_nonterminal_postition = (Token){
          .horizontal_pos = top_item->prev->prev->item.token.horizontal_pos,
          .line = top_item->prev->prev->item.token.line};
      // RPAREN should be stack top
      token_free(&top_item->item.token);
      // LPAREN should be separated by one nonterminal
      token_free(&top_item->prev->prev->item.token);
      break;
    case 6:;  // 7.  E->-tE
      // top token is E, so get the -t
      PushdownItem* unary_minus_item = top_item->prev;
      tkn_for_nonterminal_postition =
          (Token){.horizontal_pos = top_item->prev->item.token.horizontal_pos,
                  .line = top_item->prev->item.token.line};
      // apply the unary minus to the item thats at the top of the
      // OrderedExpressionStack
      node = ast_create_unary_op(ast, &unary_minus_item->item.token,
                                 expr_stack->top->node);
      token_free(&unary_minus_item->item.token);
      if (node == NULL)
        error_exit(ERR_COMPILER_INTERNAL,
                   "parser_expr.c->reduce(): failed to create a node for unary "
                   "operation in E->-tE reduce rule.");
      // remove the top item and replace it with the one with the unary minus
      // applied
      orderedexpression_stack_pop(expr_stack);
      orderedexpression_stack_push(node, expr_stack);
      break;
    case 13:;  // 14. E->!E
               // top token is E, so get the !
      PushdownItem* negation_item = top_item->prev;
      tkn_for_nonterminal_postition =
          (Token){.horizontal_pos = top_item->prev->item.token.horizontal_pos,
                  .line = top_item->prev->item.token.line};
      // apply the negation to the item thats at the top of the
      // OrderedExpressionStack
      node = ast_create_unary_op(ast, &negation_item->item.token,
                                 expr_stack->top->node);
      token_free(&negation_item->item.token);
      if (node == NULL)
        error_exit(ERR_COMPILER_INTERNAL,
                   "parser_expr.c->reduce(): failed to create a node for unary "
                   "operation in E->!E reduce rule.");
      // remove the top item and replace it with the one with the negation
      // applied
      orderedexpression_stack_pop(expr_stack);
      orderedexpression_stack_push(node, expr_stack);
      break;
    default:;  // every other rule (E[operator]E)
      // top token is E, so get the operator
      PushdownItem* operator_item = top_item->prev;
      tkn_for_nonterminal_postition =
          (Token){.horizontal_pos = operator_item->item.token.horizontal_pos,
                  .line = operator_item->item.token.line};
      // get operands
      OrderedExpressionItem* right_item = expr_stack->top;
      OrderedExpressionItem* left_item = right_item->prev;
      // apply the operator to the two tompost items on the
      // OrderedExpressionStack
      node = ast_create_binary_op(ast, &operator_item->item.token,
                                  left_item->node, right_item->node);
      token_free(&operator_item->item.token);
      if (node == NULL)
        error_exit(ERR_COMPILER_INTERNAL,
                   "parser_expr.c->reduce(): failed to create a node for "
                   "binary operation in E->E[operation]E reduce rule.");
      // remove the two topmost items and replace it with one with the binary
      // operator
      orderedexpression_stack_pop(expr_stack);
      orderedexpression_stack_pop(expr_stack);
      orderedexpression_stack_push(node, expr_stack);
      break;
  }

  // replace with nonterminal
  pushdown_stack_set_nonterminal(pushdown_stack, rule_idx,
                                 tkn_for_nonterminal_postition);
}

/**
 * @brief Parses an expression through precedence analysis into an AstNode
 * tree.
 * @param parser Pointer to parser
 * @return returns the AstNode tree created from the expression
 */
AstNode* parse_expr(Parser* parser) {
  // initialize stacks
  PushdownStack pushdown_stack = {.top = NULL};
  ExpressionToken string_boundary = {
      .type = STRINGBOUNDARY,
      .token = {
          .horizontal_pos = parser->current.horizontal_pos,
          .line =
              parser->current
                  .line}};  // the string boundary is given the position of the
                            // start of the expression for error messages if it
                            // results in one and cmp_error needs to be called
  pushdown_stack_push(string_boundary, &pushdown_stack);

  OrderedExpressionStack expression_stack = {.top = NULL};

  int parentheses_depth = 0;
  // start reading tokens
  bool running = true;
  while (running) {
    // load next token in parser.next (if it isnt there already)
    parser_peek(parser);
    // get expression token
    ExpressionToken input_tkn;
    if (parser->current.type == TOKEN_IDENTIFIER &&
        parser->next.type == TOKEN_LPAREN) {
      // funccall
      AstNode* node = parse_func_call(parser);
      // can be immediately pushed as a nonterminal.
      ExpressionToken nonterminal = {
          .type = NONTERMINAL,
          .token = {.horizontal_pos = parser->current.horizontal_pos,
                    .line = parser->current.line}};
      pushdown_stack_push(nonterminal, &pushdown_stack);
      orderedexpression_stack_push(node, &expression_stack);
      continue;
    } else if (parser->current.type == TOKEN_MINUS) {
      // minus, but which?
      bool is_unary;
      if (pushdown_stack.top->item.type == NONTERMINAL ||
          pushdown_stack.top->item.type == IDENTIFIER) {
        is_unary = false;
      } else if (pushdown_stack.top->item.type == GENERIC_TOKEN) {
        if (pushdown_stack.top->item.token.type == TOKEN_RPAREN) {
          is_unary = false;
        } else {
          is_unary = true;
        }
      } else {
        is_unary = true;
      }
      if (is_unary) {
        input_tkn.type = UNARY_MINUS;
        input_tkn.token = parser->current;
      } else {
        input_tkn.type = GENERIC_TOKEN;
        input_tkn.token = parser->current;
      }

    } else if (parser->current.type == TOKEN_LPAREN &&
               parser->next.type == TOKEN_RPAREN) {
      // unit
      AstNode* node =
          ast_create_literal(parser->ast, &parser->current, TYPE_UNIT);
      // can be immediately pushed as a nonterminal.
      if (node == NULL)
        error_exit(
            ERR_COMPILER_INTERNAL,
            "parser_expr.c->parse_expr(): failed to create a node for UNIT "
            "literal.");
      ExpressionToken nonterminal = {
          .type = NONTERMINAL,
          .token = {.horizontal_pos = parser->current.horizontal_pos,
                    .line = parser->current.line}};
      pushdown_stack_push(nonterminal, &pushdown_stack);
      orderedexpression_stack_push(node, &expression_stack);
      // read twice (to skip the second parentheses)
      parser_next(parser);
      parser_next(parser);
      continue;
    } else {  // non-special cases
      switch (parser->current.type) {
        case TOKEN_MULTIPLY:
        case TOKEN_DIVIDE:
        case TOKEN_PLUS:
        case TOKEN_LT:
        case TOKEN_LTE:
        case TOKEN_GT:
        case TOKEN_GTE:
        case TOKEN_EQ:
        case TOKEN_NEQ:
        case TOKEN_NOT:
        case TOKEN_AND:
        case TOKEN_OR:
          input_tkn.type = GENERIC_TOKEN;
          input_tkn.token = parser->current;
          break;
        case TOKEN_LPAREN:
          input_tkn.type = GENERIC_TOKEN;
          input_tkn.token = parser->current;
          break;
        case TOKEN_RPAREN:
          if (parentheses_depth == 0) {  // END OF EXPRESSION
            input_tkn.type = STRINGBOUNDARY;
            input_tkn.token =
                (Token){.horizontal_pos = parser->current.horizontal_pos,
                        .line = parser->current.line};
            if (pushdown_stack.top->item.type == NONTERMINAL &&
                pushdown_stack.top->prev != NULL) {
              if (pushdown_stack.top->prev->item.type == STRINGBOUNDARY &&
                  pushdown_stack.top->prev->prev == NULL) {
                // if the pushdown stack contains only "$E", otherwise keeps
                // running until then.
                running = false;
                continue;
              }
            }
          } else {
            input_tkn.type = GENERIC_TOKEN;
            input_tkn.token = parser->current;
          }
          break;
        case TOKEN_LIT_DOUBLE:
        case TOKEN_LIT_INT:
        case TOKEN_LIT_STRING:
        case TOKEN_KW_TRUE:
        case TOKEN_KW_FALSE:
        case TOKEN_IDENTIFIER:
          input_tkn.type = IDENTIFIER;
          input_tkn.token = parser->current;
          break;
        case TOKEN_EOL:
        case TOKEN_SEMICOLON:
        case TOKEN_KW_THEN:
        case TOKEN_KW_DO:
        case TOKEN_COMMA:
          input_tkn.type = STRINGBOUNDARY;
          input_tkn.token =
              (Token){.horizontal_pos = parser->current.horizontal_pos,
                      .line = parser->current.line};
          if (pushdown_stack.top->item.type == NONTERMINAL &&
              pushdown_stack.top->prev != NULL) {
            if (pushdown_stack.top->prev->item.type == STRINGBOUNDARY &&
                pushdown_stack.top->prev->prev == NULL) {
              // if the pushdown stack contains only "$E", otherwise keeps
              // running until then.
              running = false;
              continue;
            }
          }
          break;
        default:
          // any other token -> error:unexpected
          expression_error(
              parser->current,
              "encountered an unexpected token while parsing an expression.");
          break;
      }
    }

    // compare input and stack top in the table
    PushdownItem* top_terminal = get_top_terminal(&pushdown_stack);
    Precedence prec = table_lookup(input_tkn, top_terminal->item);

    // do an operation based on the precedence
    if (prec == LT) {
      if (input_tkn.type == GENERIC_TOKEN &&
          input_tkn.token.type == TOKEN_LPAREN) {
        parentheses_depth++;
      }
      input_tkn.token = token_save(parser);
      shift(&pushdown_stack);
      pushdown_stack_push(input_tkn, &pushdown_stack);
      parser_next(parser);
    } else if (prec == EQ) {
      parentheses_depth--;  // EQ is always a result of the comparison of two
                            // parentheses, can decrement parentheses_depth
      input_tkn.token = token_save(parser);
      pushdown_stack_push(input_tkn, &pushdown_stack);
      parser_next(parser);
    } else if (prec == GT) {
      reduce(&pushdown_stack, &expression_stack, parser->ast);
    } else {
      // error while looking up the precedence between the top terminal and
      // the input token

      if  // relation operator chaining
          ((top_terminal->item.type == GENERIC_TOKEN &&
            (top_terminal->item.token.type == TOKEN_GT ||
             top_terminal->item.token.type == TOKEN_LT ||
             top_terminal->item.token.type == TOKEN_GTE ||
             top_terminal->item.token.type == TOKEN_LTE)) &&
           (input_tkn.type == GENERIC_TOKEN &&
            (input_tkn.token.type == TOKEN_GT ||
             input_tkn.token.type == TOKEN_LT ||
             input_tkn.token.type == TOKEN_GTE ||
             input_tkn.token.type == TOKEN_LTE))) {
        cmp_error(
            "Error in precedence analysis: found chaining of relational "
            "operators in expression with",
            top_terminal->item, "and", input_tkn);

      } else if  // equivalence operator chaining
          ((top_terminal->item.type == GENERIC_TOKEN &&
            (top_terminal->item.token.type == TOKEN_EQ ||
             top_terminal->item.token.type == TOKEN_NEQ)) &&
           (input_tkn.type == GENERIC_TOKEN &&
            (input_tkn.token.type == TOKEN_EQ ||
             input_tkn.token.type == TOKEN_NEQ))) {
        cmp_error(
            "Error in precedence analysis: found chaining of equivalence "
            "operators with",
            top_terminal->item, "and", input_tkn);

      } else {
        // other incompability between expression tokens
        cmp_error("Error in precedence analysis:", top_terminal->item,
                  "cannot be followed by", input_tkn);
      }
    }
  }

  OrderedExpressionItem* result = expression_stack.top;
  if (result == NULL)
    error_exit(
        ERR_COMPILER_INTERNAL,
        "parser_expr.c->parse_expr(): precedence analysis of an expression "
        "failed to produce any results for an unknown reason");
  else if (result->prev != NULL)
    error_exit(
        ERR_COMPILER_INTERNAL,
        "parser_expr.c->parse_expr(): precedence analysis of an expression "
        "failed to fully reduce an expression for an unknown reason");

  AstNode* result_node = result->node;

  orderedexpression_stack_free(&expression_stack);
  pushdown_stack_free(&pushdown_stack);

  return result_node;
}
