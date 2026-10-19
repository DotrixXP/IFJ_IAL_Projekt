// builtin_func_transl.h
// IFJ_IAL_compiler, 16.10. 2026
// Authors: Ondrej Absolon (xabsolo00)
// Standard: C99
// Header for builtin_func_transl.c

/**
 * @brief function for generating equivalents of IFJ26 builtin functions into IFJcode26.
 * @warning expects the correct number of arguments for their corresponding functions!
 * @warning doesnt check variable types; expects semantic analysis to cover this and break if the wrong type is passed into an IFJ26 function 
 * 
 * @todo this should probably be remade to accept the symtable's representation of the function identifiers; rather than strings containing them
 * 
 * @param func identifier of built-in function 
 * @param args function arguments: (<var> or <symb>) strings for functions that take these, in order, formatted as IFJcode26 variables or constants
 * @return string containing resulting IFJcode26 code. On failure (such as with malloc) returns NULL
 */
char* translate_builtin_function(char* func,char** args);