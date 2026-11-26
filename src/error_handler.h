// error_handler.h
// IFJ_IAL_compiler, 27.10. 2026
// Authors: Ondrej Absolon (xabsolo00)
// Standard: C99
// Header for error_handler.c

#ifndef ERROR_HANDLER_H
#define ERROR_HANDLER_H

#include <stdbool.h>

/**
 * @brief compiler error codes (see: IFJ/IAL proj specification)
 */
typedef enum {
  ERR_LEX = 1,
  ERR_SYNTAX = 2,
  ERR_SEMANTIC_UNDEF = 3,
  ERR_SEMANTIC_REDEF = 4,
  ERR_SEMANTIC_ARGUMENTS = 5,
  ERR_SEMANTIC_TYPES = 6,
  ERR_SEMANTIC_CONST_OVERWRITE_ATTEMPT = 7,
  ERR_SEMANTIC_OTHER = 10,
  ERR_COMPILER_INTERNAL = 99
} ErrorCode;

/**
 * @brief struct for containing either a dynamic or constant text message
 */
typedef struct {
  bool is_dynamic;
  union {
    const char* constant;
    char* dynamic;
  } text;
} Message;

/**
 * @param code error code
 * @param msg error message as string
 */
typedef struct {
  ErrorCode code;
  Message msg;
} Error;

/**
 * @brief writes an error message to stderr and exits with a specified error
 * code
 *
 * @note Always exits; let C99 compilers recognize the unreachable paths after
 * it.
 *
 * @param error Error struct containing a string with an error message (either a
 * string literal or a dynamic string -> thats freed in this case) and an error
 * code
 */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((noreturn))
#endif
void error_handler(Error error);

/**
 * @brief Wrapper for error_handler. Automatically creates Error struct from
 * code and const string.
 *
 * @note Always exits; let C99 compilers recognize the unreachable paths after
 * it.
 *
 * @param code error code
 * @param message error message as const string
 */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((noreturn))
#endif
void error_exit(ErrorCode code, const char* message);
#endif  // ERROR_HANDLER_H
