// builtin_func_transl.c
// IFJ_IAL_compiler, 16.10. 2026
// Authors: Ondrej Absolon (xabsolo00)
// Standard: C99
// Generator of IFJcode26 equivalents to IFJ26's builtin functions
#include <stddef.h>
#include <string.h>

char* translate_builtin_function();

char* func_print(char* value);

char* func_readLine();

char* func_readInt();

char* func_readDouble();

char* func_toStr(char* value);

char* func_toInt(char* value);

char* func_strLength(char* value);

char* func_subStr(char* value,char* start, char* end);

char* func_ord(char* value,char* index);

char* func_chr(char* value);

