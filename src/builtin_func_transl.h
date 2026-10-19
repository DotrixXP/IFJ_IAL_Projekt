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
 * @param func identifier of built-in function 
 * @param args function arguments: (<var> or <symb>) strings for functions that take these, in order, formatted as IFJcode26 variables or constants
 * @return string containing resulting IFJcode26 code. On failure (such as with malloc) returns NULL
 */
char* translate_builtin_function(char* func,char** args);

/**
 * @brief function to generate the IFJ26 print() function in IFJcode26
 * @param value print argument as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "string@Hello\032World!\010") that contains a value of any type; if the source code had value of unit type passed into the function, pass "string@()" into this
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_print(char* value);

/**
 * @brief function to generate the IFJ26 readLine() function in IFJcode26
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_readLine();

/**
 * @brief function to generate the IFJ26 readInt() function in IFJcode26
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_readInt();

/**
 * @brief function to generate the IFJ26 readDouble() function in IFJcode26
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_readDouble();

/**
 * @brief function to generate the IFJ26 toStr() function in IFJcode26
 * @param value toStr argument as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "string@Hello\032World!\010") that contains a value of any type; if the source code had value of unit type passed into the function, pass "string@()" into this
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_toStr(char* value);

/**
 * @brief function to generate the IFJ26 toInt() function in IFJcode26
 * @param value toInt argument as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "float@0x1.2666666666666p+0") that contains a float
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_toInt(char* value);

/**
 * @brief function to generate the IFJ26 strLength() function in IFJcode26
 * @param value strLenght argument as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "string@Hello\032World!\010") that contains a string
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_strLength(char* value);

/**
 * @brief function to generate the IFJ26 subStr() function in IFJcode26
 * @param value subStr target as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "string@Hello\032World!\010") that contains a string
 * @param start subStr starting index as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "int@4") that contains an int
 * @param start subStr ending index as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "int@4") that contains an int
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_subStr(char* value,char* start, char* end);

/**
 * @brief function to generate the IFJ26 ord() function in IFJcode26
 * @param value ord target as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "string@Hello\032World!\010") that contains a string
 * @param index ord index as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "int@4") that contains an int
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_ord(char* value,char* index);

/**
 * @brief function to generate the IFJ26 chr() function in IFJcode26
 * @param value chr argument as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "int@4") that contains an int
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_chr(char* value);
