// codegen.h
// IFJ_IAL_compiler, 10. 11. 2026
// Authors: Matej Stanicek (xstanim00)
// Standard: C99
// Header file for code generation into ifj26code
//
// Overview of the generated code:
//
//   .IFJcode26
//   DEFVAR GF@$discard        # sink for values nobody uses
//   CREATEFRAME
//   CALL func$<main>          # run the @main function
//   EXIT int@0
//   LABEL func$<name>         # one block per user function
//   PUSHFRAME
//   DEFVAR LF@$t1 ...         # scratch registers + every local, hoisted
//   ...body...
//   PUSHS nil@nil             # implicit () result
//   POPFRAME
//   RETURN
//   ...builtin helper routines (readInt, subStr, ord...) if they were used...
//
// Conventions:
// - Every expression leaves exactly one value on the data stack.
// - Every call (user or builtin) leaves exactly one value on the data stack,
//   Unit is represented as nil@nil.
// - Parameters are LF@%0, LF@%1, ...; locals are LF@<name>$<k>, where k is
//   unique within the function, so shadowed variables never collide.

#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdbool.h>
#include <stdio.h>

#include "ast.h"

/**
 * @brief Generates IFJcode26 for the whole program to output.
 *
 * Expects an AST that already passed semantic analysis. Expression types are
 * taken from data_type; where it is still TYPE_UNKNOWN, codegen derives the
 * type from operands, variables and function signatures.
 *
 * @return true on success, false on invalid input, unsupported node or I/O or
 * allocation failure (caller should report internal error 99).
 */
bool cgen_generate(const Ast* ast, FILE* output);

#endif  // CODEGEN_H
