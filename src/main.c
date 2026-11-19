#include <stdbool.h>

#include "ast.h"
#include "codegen.h"
#include "error_handler.h"
#include "parser.h"
#include "scanner.h"
#include "semantic.h"
#include "symtable.h"

int main(void) {
  Ast ast = {0};
  parse_program(&ast);
  scanner_free_function_list();
  scanner_free_stack();

  SymTable* symbols = symtable_init();
  if (symbols == NULL) {
    ast_destroy(&ast);
    error_exit(ERR_COMPILER_INTERNAL, "Failed to initialize the symbol table");
  }

  semantic_analyze(&ast, symbols);
  bool generated = cgen_generate(&ast, stdout);

  symtable_free(symbols);
  ast_destroy(&ast);

  if (!generated) {
    error_exit(ERR_COMPILER_INTERNAL, "Failed to generate IFJcode26");
  }

  return 0;
}
