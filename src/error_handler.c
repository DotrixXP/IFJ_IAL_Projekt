// error_handler.c
// IFJ_IAL_compiler, 27.10. 2026
// Authors: Ondrej Absolon (xabsolo00)
// Standard: C99
// Unified error handling

#include "error_handler.h"

#include <stdio.h>
#include <stdlib.h>

void error_handler(Error error) {
  char* msg;

  if (error.msg == NULL)
    msg = "unspecified";
  else
    msg = error.msg;

  switch (error.code) {
    case ERR_LEX:
      fprintf(stderr, "Lexical error: %s\n", msg);
      break;
    case ERR_SYNTAX:
      fprintf(stderr, "Syntactic error: %s\n", msg);
      break;
    case ERR_SEMANTIC_UNDEF:
      fprintf(stderr, "Semantic error (undefined): %s\n", msg);
      break;
    case ERR_SEMANTIC_REDEF:
      fprintf(stderr, "Semantic error (redefined): %s\n", msg);
      break;
    case ERR_SEMANTIC_ARGUMENTS:
      fprintf(stderr, "Semantic error (arg/param count/type): %s\n", msg);
      break;
    case ERR_SEMANTIC_TYPES:
      fprintf(stderr, "Semantic error (type compatibility): %s\n", msg);
      break;
    case ERR_SEMANTIC_CONST_OVERWRITE_ATTEMPT:
      fprintf(stderr, "Semantic error (constant overwrite attempt): %s\n", msg);
      break;
    case ERR_SEMANTIC_OTHER:
      fprintf(stderr, "Semantic error: %s\n", msg);
      break;
    case ERR_COMPILER_INTERNAL:
      fprintf(stderr, "Internal compiler error: %s\n", msg);
      break;
    default:
      break;
  }

  free(error.msg);
  exit(error.code);
}