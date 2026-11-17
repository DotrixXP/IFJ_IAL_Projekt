// prcedence_analysis.c
// IFJ_IAL_compiler, 9.11.2026
// Authors: Ondrej Absolon (xabsolo00)
// Standard: C99
// Module for parsing expressions and determining the precedence of their
// operations

#include <stdbool.h>
#include <stdlib.h>

#include "parser_private.h"
#include "types.h"

typedef enum { GT, LT, EQ, ERR, END } Precedence;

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

/**
 * @brief list of expression tokens in the order that they appear on the
 * precedence table
 */
const ExpressionToken TABLE_ORDER[PREC_TABLE_SIZE] = {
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
    {.type = GENERIC_TOKEN, .token.type = TOKEN_LPAREN},
    {.type = GENERIC_TOKEN, .token.type = TOKEN_RPAREN},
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
      if (token1.token.type == token2.token.type)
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

#define RULE_CNT 13
const Rule RULES[RULE_CNT] = {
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
};

typedef struct PushdownItem PushdownItem;

struct PushdownItem {
  ExpressionToken item;
  PushdownItem* next;
  PushdownItem* prev;
};

typedef struct {
  PushdownItem* top;
} PushdownStack;

/**
 * @brief adds an token on top of the PushdownStack
 * @param token the token to add there
 * @param stack the stack to add it onto
 * @return returns false if malloc fails
 */
bool pushdown_stack_push(ExpressionToken token, PushdownStack* stack) {
  PushdownItem* new_item = malloc(sizeof(PushdownItem));
  if (new_item == NULL) return false;
  new_item->item = token;

  if (stack->top == NULL)
    stack->top = new_item;
  else {
    new_item->prev = stack->top;
    stack->top->next = new_item;
    stack->top = new_item;
  }
  return true;
}

void pushdown_stack_free(PushdownStack* stack) {
  PushdownItem* item_to_remove = stack->top;
  while (item_to_remove != NULL) {
    stack->top = item_to_remove->prev;
    free(item_to_remove);
    item_to_remove = stack->top;
  }
}

/**
 * @brief replaces contents of the pushdownstack (up to the PROCESSED_MARK) with
 * a NONTERMINAL
 * @param stack the stack to set the NONTERMINAL on
 * @param proc_mark_item stack item that is the PROCESSED_MARK from where to
 * replace with a NONTERMINAL
 * @param rule_idx index of the rule (from RULES) to set a NONTERMINAL by
 * @return returns false in case of failure (ex. malloc failure while adding a
 * NONTERMINAL to the stack)
 */
bool pushdown_stack_set_nonterminal(PushdownStack* stack,
                                    PushdownItem* proc_mark_item,
                                    size_t rule_idx) {
  if (rule_idx >= RULE_CNT) return false;  // idx out of bounds
  Rule rule = RULES[rule_idx];

  // remove elements that were merged into the nonterminal
  for (size_t i = 0; i < rule.token_cnt; i++) {
    PushdownItem* item_to_remove = proc_mark_item->next;
    PushdownItem* next_item = item_to_remove->next;
    proc_mark_item->next = next_item;
    if (next_item != NULL) {
      next_item->prev = proc_mark_item;
    }
  }
  PushdownItem* preceeding_item = proc_mark_item->prev;

  if (proc_mark_item->next == NULL) {  // proc_mark_item is on the new top
    stack->top = preceeding_item;
  } else
    preceeding_item->next = proc_mark_item->next;

  free(proc_mark_item);

  // add new NONTERMINAL item to replace them
  PushdownItem* new_nonterminal = malloc(sizeof(PushdownItem));
  if (new_nonterminal == NULL) return false;
  ExpressionToken tkn = {.type = NONTERMINAL};
  new_nonterminal->item = tkn;

  if (preceeding_item->next == NULL) {
    new_nonterminal->next = NULL;
    stack->top = new_nonterminal;
  } else {
    new_nonterminal->next = preceeding_item->next;
  }
  preceeding_item->next = new_nonterminal;
  new_nonterminal->prev = preceeding_item;

  return true;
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
 * @return returns false if malloc fails
 */
bool orderedexpression_stack_push(AstNode* node,
                                  OrderedExpressionStack* stack) {
  OrderedExpressionItem* new_item = malloc(sizeof(OrderedExpressionItem));
  if (new_item == NULL) return false;

  new_item->node = node;

  if (stack->top == NULL)
    stack->top = new_item;
  else {
    new_item->prev = stack->top;
    stack->top = new_item;
  }
  return true;
}

/**
 * @brief pop function for the OrderedExpressionStack
 * @param stack the stack to pop
 */
void orderedexpression_stack_pop(OrderedExpressionStack* stack) {
  OrderedExpressionItem* new_top = stack->top->prev;
  free(stack->top);
  stack->top = new_top;
}

/**
 * @brief free function for the OrderedExpressionStack
 * @param stack the stack to free
 */
void orderedexpression_stack_free(OrderedExpressionStack* stack) {
  while (stack->top != NULL) orderedexpression_stack_pop(stack);
}

/**
 * @brief gets the terminal that is the closest to the top of its stack
 * @param stack the PushdownStack to get it from
 * @return returns the PushdownStack item with the terminal
 */
PushdownItem* get_top_terminal(PushdownStack* stack) {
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
 * @return returns false if adding a PROCESSED_MARKER is unsuccessfull (malloc
 * failed)
 */
bool shift(PushdownStack* stack) {
  PushdownItem* top_terminal = get_top_terminal(stack);

  PushdownItem* prcsd_mrkr = malloc(sizeof(PushdownItem));
  if (prcsd_mrkr == NULL) return false;
  ExpressionToken tkn = {.type = PROCESSED_MARKER};
  prcsd_mrkr->item = tkn;

  prcsd_mrkr->prev = top_terminal;
  prcsd_mrkr->next = top_terminal->next;
  top_terminal->next = prcsd_mrkr;

  return true;
}

/**
 * @brief function to get the index of the rule that can be used to reduce the
 * top (non)terminals into a nonterminal
 * @param stack the stack for which to get the rule
 * @return returns the index of the rule, or -1 if it couldnt be found.
 */
int get_rule(PushdownStack* stack) {
  // get token count
  PushdownItem* itm = stack->top;
  size_t tkn_cnt = 0;
  while(itm->item.type != PROCESSED_MARKER)
  {
    tkn_cnt++;
    itm = itm->prev;
  }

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
 * @brief performs a reduce operation -> reduces a combination of (non)terminals
 * into a nonterminal based on preset rules. Based on those rules, also adds an
 * item (identifier,operator,..) into the expression stack as an AstNode ->
 * @param pushdown_stack the PushdownStack on which to perform the reduce
 * operation
 * @param expr_stack the OrderedExpressionStack onto which the identifiers and
 * operators of the expression are added in reverse polish order
 * @param ast Ast structure to create AstNodes from the pushdownstack tokens and
 * add them onto the ordered expression stack
 * @return returns false if reduce operation failed
 */
bool reduce(PushdownStack* pushdown_stack, OrderedExpressionStack* expr_stack,
            Ast* ast) {
  // get rule
  int rule_idx = get_rule(pushdown_stack);

  PushdownItem* top_item = pushdown_stack->top;

  // add to ordered expression stack
  AstNode* node;
  switch (rule_idx) {
    case -1:  // couldnt match to rule
      return false;
    case 0:  // 1.  E->i
      node = ast_create_identifier(ast, &top_item->item.token, TYPE_UNKNOWN);
      if (node == NULL) return false;
      if (!orderedexpression_stack_push(node, expr_stack)) return false;
      break;
    case 5:  // 6.  E->(E)
      // the expression inside the parentheses is already going to be on the
      // OrderedExpressionStack, so just need to reduce the parentheses into a
      // single nonterminal
      break;
    case 6:;  // 7.  E->-tE
      // top token is E, so get the -t
      PushdownItem* unary_minus_item = top_item->prev;
      // apply the unary minus to the item thats at the top of the
      // OrderedExpressionStack
      node = ast_create_unary_op(ast, &unary_minus_item->item.token, expr_stack->top->node);
      if (node == NULL) return false;
      // remove the top item and replace it with the one with the unary minus
      // applied
      orderedexpression_stack_pop(expr_stack);
      if (!orderedexpression_stack_push(node, expr_stack)) return false;
      break;
    default:;  // every other rule (E[operator]E)
      // top token is E, so get the operator
      PushdownItem* operator_item = top_item->prev;
      // get operands
      OrderedExpressionItem* right_item = expr_stack->top;
      OrderedExpressionItem* left_item = right_item->prev;
      // apply the operator to the two tompost items on the
      // OrderedExpressionStack
      node = ast_create_binary_op(ast, &operator_item->item.token, left_item->node,
                                  right_item->node);
      if (node == NULL) return false;
      // remove the two topmost items and replace it with one with the binary
      // operator
      orderedexpression_stack_pop(expr_stack);
      orderedexpression_stack_pop(expr_stack);
      if (!orderedexpression_stack_push(node, expr_stack)) return false;
      break;
  }

  // get PROCESSED_MARKER
  PushdownItem* prc_mrkr = pushdown_stack->top;
  while (prc_mrkr->item.type != PROCESSED_MARKER) prc_mrkr = prc_mrkr->prev;
  // replace with nonterminal
  if (!pushdown_stack_set_nonterminal(pushdown_stack, prc_mrkr, rule_idx))
    return false;

  return true;
}



AstNode* parse_expression(Parser* parser) {
  // initialize stacks
  PushdownStack pushdown_stack = {.top = NULL};
  ExpressionToken string_boundary = {.type = STRINGBOUNDARY};
  pushdown_stack_push(string_boundary, &pushdown_stack);

  OrderedExpressionStack expression_stack = {.top = NULL};
  bool encountered_error = false;

  // start reading tokens
  bool running = true;
  while (running) {

    if(encountered_error) {
      running = false;
      continue;
    }

    // load next token in parser.next (if it isnt there already)
    parser_peek(parser);
    // get expression token
    ExpressionToken input_tkn;
    if (parser->current.type == TOKEN_IDENTIFIER &&
        (parser->next.type == TOKEN_LPAREN || parser->next.type == TOKEN_DOT)) {
      // funccall
      AstNode* node = parse_func_call(parser);
      // can be immediately pushed as a nonterminal.
      ExpressionToken nonterminal = {.type = NONTERMINAL};
      if (!pushdown_stack_push(nonterminal, &pushdown_stack))
        encountered_error = true;
      if (!orderedexpression_stack_push(node, &expression_stack))
        encountered_error = true;
      // read next token
      parser_next(parser);
      continue;
    } else if (parser->current.type == TOKEN_MINUS &&
               (parser->next.type == TOKEN_LPAREN ||
                parser->next.type == TOKEN_IDENTIFIER ||
                parser->next.type == TOKEN_LIT_DOUBLE ||
                parser->next.type == TOKEN_LIT_INT ||
                parser->next.type == TOKEN_LIT_STRING)) {
      // unary minus
      input_tkn.type = UNARY_MINUS;
      input_tkn.token = parser->current;
    } else if (parser->current.type == TOKEN_LPAREN &&
               parser->next.type == TOKEN_RPAREN) {
      // unit
      AstNode* node = ast_create_identifier(parser->ast, &parser->current, TYPE_UNIT);
      // can be immediately pushed as a nonterminal.
      ExpressionToken nonterminal = {.type = NONTERMINAL};
      if (!pushdown_stack_push(nonterminal, &pushdown_stack))
        encountered_error = true;
      if (!orderedexpression_stack_push(node, &expression_stack))
        encountered_error = true;
      // read next token
      parser_next(parser);
      continue;
    } else {  // non-special cases
      switch (parser->current.type) {
        case TOKEN_MULTIPLY:
        case TOKEN_DIVIDE:
        case TOKEN_PLUS:
        case TOKEN_MINUS:
        case TOKEN_LT:
        case TOKEN_LTE:
        case TOKEN_GT:
        case TOKEN_GTE:
        case TOKEN_EQ:
        case TOKEN_NEQ:
        case TOKEN_LPAREN:
        case TOKEN_RPAREN:
          input_tkn.type = GENERIC_TOKEN;
          input_tkn.token = parser->current;
          break;
        case TOKEN_LIT_DOUBLE:
        case TOKEN_LIT_INT:
        case TOKEN_LIT_STRING:
        case TOKEN_IDENTIFIER:
          input_tkn.type = IDENTIFIER;
          input_tkn.token = parser->current;
          break;
        default:
          // any other token -> treat as end of expression
          input_tkn.type = STRINGBOUNDARY;
          if (pushdown_stack.top->item.type == NONTERMINAL &&
              pushdown_stack.top->prev != NULL) {
            if (pushdown_stack.top->prev->item.type == STRINGBOUNDARY &&
                pushdown_stack.top->prev->prev == NULL) {
              // if the pushdown stack contains only "$E"
              running = false;
              continue;
            }
          }
          break;
      }
    }

    if(encountered_error) {
      running = false;
      continue;
    }
    
    // compare input and stack top in the table
    PushdownItem* top_terminal = get_top_terminal(&pushdown_stack);
    Precedence prec = table_lookup(input_tkn, top_terminal->item);

    // do an operation based on the precedence
    if (prec == LT) {
      shift(&pushdown_stack);
      if (!pushdown_stack_push(input_tkn, &pushdown_stack))
        encountered_error = true;
      parser_next(parser);
    } else if (prec == EQ) {
      if (!pushdown_stack_push(input_tkn, &pushdown_stack))
        encountered_error = true;
      parser_next(parser);
    } else if (prec == GT) {
      if (!reduce(&pushdown_stack, &expression_stack, parser->ast))
        encountered_error = true;
    } else {
      // error while looking up the precedence between the top terminal and the
      // input token
      encountered_error = true;
      running = false;
    }
  }

  OrderedExpressionItem* result = expression_stack.top;
  if(result == NULL) encountered_error = true;
  else if(result->prev != NULL) encountered_error = true;

  orderedexpression_stack_free(&expression_stack);
  pushdown_stack_free(&pushdown_stack);

  if(encountered_error) return NULL;

  return result->node;
}