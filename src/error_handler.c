// error_handler.c
// IFJ_IAL_compiler, 27.10. 2026
// Authors: Ondrej Absolon (xabsolo00)
// Standard: C99
// Unified error handling

#include "error_handler.h"

#include <stdio.h>
#include <stdlib.h>

void error_handler(Error error) {
  const char* err_prefix;

  switch (error.code) {
    case ERR_LEX:
      err_prefix = "Lexical error";
      break;
    case ERR_SYNTAX:
      err_prefix = "Syntactic error";
      break;
    case ERR_SEMANTIC_UNDEF:
      err_prefix = "Semantic error (undefined)";
      break;
    case ERR_SEMANTIC_REDEF:
      err_prefix = "Semantic error (redefined)";
      break;
    case ERR_SEMANTIC_ARGUMENTS:
      err_prefix = "Semantic error (arg/param count/type)";
      break;
    case ERR_SEMANTIC_TYPES:
      err_prefix = "Semantic error (type compatibility)";
      break;
    case ERR_SEMANTIC_CONST_OVERWRITE_ATTEMPT:
      err_prefix = "Semantic error (constant overwrite attempt)";
      break;
    case ERR_SEMANTIC_OTHER:
      err_prefix = "Semantic error";
      break;
    case ERR_COMPILER_INTERNAL:
      err_prefix = "Internal compiler error";
      break;
    default:
      err_prefix = "undefined";
      break;
  }

  if (error.msg.is_dynamic) {
    if (error.msg.text.dynamic == NULL) {
      fprintf(stderr, "%s: %s\n", err_prefix, "unspecified");
    } else {
      fprintf(stderr, "%s: %s\n", err_prefix, error.msg.text.dynamic);
      free(error.msg.text.dynamic);
    }

  } else {
    fprintf(stderr, "%s: %s\n", err_prefix, error.msg.text.constant);
  }

  exit(error.code);
}

void error_exit(ErrorCode code, const char* message) {
  Error error = {.code = code,
                 .msg = {.is_dynamic = false, .text.constant = message}};

  error_handler(error);
}
