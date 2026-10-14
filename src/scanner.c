// scanner.c
// IFJ_IAL_compiler, 9.10. 2026
// Authors: Michal Knop (xknopmi00), Dominik Pazdera (xpazded00)
// Standard: C99
// Lexical Analyzer for IFJ26 language.

#include "scanner.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
/**
 * @brief Strips given input in stdin of all comments and empty lines and
 *        outputs to stdout.
 */
void strip_input() {
  FILE* fptr = stdin;
  uint32_t state = 0;
  int32_t char_read;
  bool has_code = false;

  while ((char_read = getc(fptr)) != EOF) {
    switch (state) {
      case 0:
        if (char_read == '/')
          state = 1;
        else if (char_read == '"') {
          putchar('"');
          has_code = true;
          state = 6;
        } else if (char_read == '\'') {
          putchar('\'');
          has_code = true;
          state = 8;
        } else if (char_read == '\n') {
          if (has_code) {
            putchar(char_read);
            has_code = false;
          }
          break;
        } else {
          putchar(char_read);
          has_code = true;
        }
        break;

      case 1:
        if (char_read == '*')
          state = 2;
        else if (char_read == '/')
          state = 4;
        else {
          putchar('/');
          putchar(char_read);
          has_code = true;
          state = 0;
        }
        break;

      case 2:
        if (char_read == '*') state = 3;
        break;

      case 3:
        if (char_read == '/') {
          if (has_code) {
            putchar(' ');
          }
          state = 0;
        } else if (char_read != '*')
          state = 2;
        break;

      case 4:
        if (char_read == '\\')
          state = 5;
        else if (char_read == '\n') {
          if (has_code) {
            putchar('\n');
            has_code = false;
          }
          state = 0;
        }
        break;

      case 5:
        if (char_read != '\\') state = 4;
        break;

      case 6:
        if (char_read == '\\') {
          putchar('\\');
          state = 7;
        } else if (char_read == '"') {
          putchar('"');
          state = 0;
        } else
          putchar(char_read);
        break;

      case 7:
        putchar(char_read);
        state = 6;
        break;

      case 8:
        if (char_read == '\\') {
          putchar('\\');
          state = 9;
        } else if (char_read == '\'') {
          putchar('\'');
          state = 0;
        } else
          putchar(char_read);
        break;

      case 9:
        putchar(char_read);
        state = 8;
        break;
    }
  }
}
