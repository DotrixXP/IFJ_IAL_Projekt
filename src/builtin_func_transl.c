// builtin_func_transl.c
// IFJ_IAL_compiler, 16.10. 2026
// Authors: Ondrej Absolon (xabsolo00)
// Standard: C99
// Generator of IFJcode26 equivalents to IFJ26's builtin functions
#include "builtin_func_transl.h"
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/**
 * @brief function to generate the IFJ26 print() function in IFJcode26
 * @param value print argument as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "string@Hello\032World!\010") that contains a value of any type; if the source code had value of unit type passed into the function, pass "string@()" into this
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_print(char* value)
{
    if (value == NULL) return NULL;

    const char* prnt = "WRITE ";

    size_t size = strlen(prnt) + strlen(value) + 1 + 1;
    char* result = malloc(size);
    if (result == NULL) return NULL;

    strcpy(result,prnt);
    strcat(result,value);
    strcat(result,"\n");

    return result;
}

/**
 * @brief function to generate the IFJ26 readLine() function in IFJcode26
 * @param return_var string representing the variable to which the function assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_readLine(char* return_var)
{
    if (return_var == NULL) return NULL;

    const char* format =
    "READ %s string\n";

    size_t size = strlen(format) - 2 + strlen(return_var) + 1;
    char* result = malloc(size);
    if (result == NULL) return NULL;

    snprintf(result,size,format,return_var);

    return result;
}

/**
 * @brief function to generate the IFJ26 readInt() function caller in IFJcode26
 * @attention this does not generate the function itself, but only its caller! if the function is used, its logic must be added into the resulting IFJcode25 code. You can get its instructions with the gen_readInt() function.
 * @param return_var string representing the variable to which the function assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_readInt(char* return_var)
{
    if (return_var == NULL) return NULL;

    const char* format = 
    "CALL readInt\n"
    "POPS %s\n";

    size_t size = strlen(format) - 3*2 + strlen(return_var)*3 + 1;
    char* result = malloc(size);
    if (result == NULL) return NULL;

    snprintf(result,size,format,return_var,return_var,return_var);
    return result;
}
/**
 * @brief function to generate the logic of IFJ26's readInt() function as IFJcode26 instructions
 * @return string containing the resulting instructions; or NULL in case of failure; to keep it consistent with the other functions in this file it is also returned as a pointer to memory that should be freed.
 */
char* gen_readInt()
{
    const char* instructions =
    "LABEL readInt\n"
    "CREATEFRAME\n"
    "PUSHFRAME\n"
    "DEFVAR LF@result\n"
    "READ LF@result int\n"
    "JUMPIFNEQ readDouble_fail LF@result nil@nil\n"
    "MOVE LF@result int@0\n"
    "LABEL readInt_end\n"
    "PUSHS LF@result\n"
    "POPFRAME\n"
    "RETURN\n";
    char* result = malloc(strlen(instructions) + 1);
    if (result == NULL) return NULL;
    strcpy(result,instructions);
    return result;
}

/**
 * @brief function to generate the IFJ26 readDouble() function caller in IFJcode26
 * @attention this does not generate the function itself, but only its caller! if the function is used, its logic must be added into the resulting IFJcode25 code. You can get its instructions with the gen_readDouble() function.
 * @param return_var string representing the variable to which the function assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_readDouble(char* return_var)
{
    if (return_var == NULL) return NULL;

    const char* format = 
    "CALL readDouble\n"
    "POPS %s\n";

    
    size_t size = strlen(format) - 3*2 + strlen(return_var)*3 + 1;
    char* result = malloc(size);
    if (result == NULL) return NULL;

    snprintf(result,size,format,return_var,return_var,return_var);
    return result;
}
/**
 * @brief function to generate the logic of IFJ26's readDouble() function as IFJcode26 instructions
 * @return string containing the resulting instructions; or NULL in case of failure; to keep it consistent with the other functions in this file it is also returned as a pointer to memory that should be freed.
 */
char* gen_readDouble()
{
    const char* instructions =
    "LABEL readDouble\n"
    "CREATEFRAME\n"
    "PUSHFRAME\n"
    "DEFVAR LF@result\n"
    "READ LF@result float\n"
    "JUMPIFNEQ readDouble_fail LF@result nil@nil\n"
    "MOVE LF@result float@0x0p+0\n"
    "LABEL readDouble_end\n"
    "PUSHS LF@result\n"
    "POPFRAME\n"
    "RETURN\n";
    char* result = malloc(strlen(instructions) + 1);
    if (result == NULL) return NULL;
    strcpy(result,instructions);
    return result;
}

/**
 * @brief function to generate the IFJ26 toStr() function in IFJcode26
 * @param value toStr argument as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "string@Hello\032World!\010") that contains a value of any type; if the source code had value of unit type passed into the function, pass "string@()" into this
 * @param return_var string representing the variable to which the function assigns its result (formated as e.g., "LF@var_name")
 * @param type string containing the identifier of the variable
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_toStr(char* value, char* return_var,char* type)
{
    if(value == NULL || return_var == NULL || type == NULL) return NULL; 
    char* result;
    char* format;
    if (strcmp(type,"string") == 0)
    {
        format = "MOVE %s %s\n";
    }
    else if (strcmp(type,"int") == 0)
    {
        format = "INT2STR %s %s\n";
    }
    else if (strcmp(type,"double") == 0)
    {
        format = "FLOAT2STR %s %s\n";
    }
    else if (strcmp(type,"unit") == 0)
    {
        format = "MOVE %s string@()\n";

        size_t size = strlen(format) - 2 + strlen(return_var) + 1;
        result = malloc(size);
        if (result == NULL) return NULL;

        snprintf(result,size,format,return_var);
        return result;
    }
    else return NULL;

    size_t size = strlen(format) - 2*2 + strlen(return_var) + strlen(value) + 1;
    result = malloc(size);
    if (result == NULL) return NULL;

    snprintf(result,size,format,return_var,value);
    return result;


}

/**
 * @brief function to generate the IFJ26 toInt() function in IFJcode26
 * @param value toInt argument as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "float@0x1.2666666666666p+0") that contains a float
 * @param return_var string representing the variable to which the function assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_toInt(char* value, char* return_var)
{
    if(value == NULL || return_var == NULL) return NULL;
    const char* format =
    "FLOAT2INT %s %s\n";

    size_t size = strlen(format) - 2*2 + strlen(return_var) + strlen(value) + 1;
    char* result = malloc(size);
    if (result == NULL) return NULL;

    snprintf(result,size,format,return_var,value);
    return result;
}

/**
 * @brief function to generate the IFJ26 strLength() function in IFJcode26
 * @param value strLenght argument as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "string@Hello\032World!\010") that contains a string
 * @param return_var string representing the variable to which the function assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_strLength(char* value, char* return_var)
{
    if(value == NULL || return_var == NULL) return NULL;
    const char* format =
    "STRLEN %s %s\n";

    size_t size = strlen(format) - 2*2 + strlen(return_var) + strlen(value) + 1;
    char* result = malloc(size);
    if (result == NULL) return NULL;

    snprintf(result,size,format,return_var,value);
    return result;
}

/**
 * @brief function to generate the IFJ26 subStr() function caller in IFJcode26
 * @attention this does not generate the function itself, but only its caller! if the function is used, its logic must be added into the resulting IFJcode25 code. You can get its instructions with the gen_subStr() function.
 * @param value subStr target as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "string@Hello\032World!\010") that contains a string
 * @param start subStr starting index as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "int@4") that contains an int
 * @param end subStr ending index as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "int@4") that contains an int
 * @param return_var string representing the variable to which the function assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_subStr(char* value,char* start, char* end, char* return_var)
{
    if(value == NULL || start == NULL || end == NULL || return_var == NULL) return NULL;
    const char* format =
    "PUSHS %s\n" 
    "PUSHS %s\n"
    "PUSHS %s\n"
    "CALL subStr\n"
    "POPS %s\n";

    size_t size = strlen(format) - 2*4 + strlen(value) + strlen(start) + strlen(end) + strlen(return_var) + 1;
    char* result = malloc(size);
    if (result == NULL) return NULL;

    snprintf(result,size,format,end,start,value,return_var);
    return result;
}

/**
 * @brief function to generate the logic of IFJ26's subStr() function as IFJcode26 instructions
 * @return string containing the resulting instructions; or NULL in case of failure; to keep it consistent with the other functions in this file it is also returned as a pointer to memory that should be freed.
 */
char* gen_subStr()
{
    const char* instructions =
        "LABEL subStr\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@string\n"
        "POPS LF@string\n"
        "DEFVAR LF@start\n"
        "POPS LF@start\n"
        "DEFVAR LF@end\n"
        "POPS LF@end\n"
        "DEFVAR LF@result\n"
        "DEFVAR LF@cmp_result\n"
        "LT LF@cmp_result LF@start int@0\n"
        "JUMPIFEQ subStr_fail LF@cmp_result bool@true\n"
        "LT LF@cmp_result LF@end int@0\n"
        "JUMPIFEQ subStr_fail LF@cmp_result bool@true\n"
        "GT LF@cmp_result LF@start LF@end\n"
        "JUMPIFEQ subStr_fail LF@cmp_result bool@true\n"
        "DEFVAR LF@subStr_str_len\n"
        "STRLEN LF@subStr_str_len GF@str\n"
        "GT LF@cmp_result LF@start LF@subStr_str_len\n"
        "JUMPIFEQ subStr_fail LF@cmp_result bool@true\n"
        "JUMPIFEQ subStr_fail LF@start LF@subStr_str_len\n"
        "GT LF@cmp_result LF@end LF@subStr_str_len\n"
        "JUMPIFEQ subStr_fail LF@cmp_result bool@true\n"
        "MOVE LF@result string@\n"
        "DEFVAR LF@i\n"
        "MOVE LF@i GF@start\n"
        "DEFVAR LF@char\n"
        "LABEL subStr_loop\n"
        "JUMPIFEQ subStr_end LF@i GF@end\n"
        "GETCHAR LF@char GF@str LF@i\n"
        "CONCAT LF@result LF@result LF@char\n"
        "ADD LF@i LF@i int@1\n"
        "JUMP subStr_loop\n"
        "JUMP subStr_end\n"
        "LABEL subStr_fail\n"
        "EXIT int@40\n"
        "LABEL subStr_end\n"
        "PUSHS LF@result\n"
        "POPFRAME\n"
        "RETURN\n";
    char* result = malloc(strlen(instructions) + 1);
    if (result == NULL) return NULL;
    strcpy(result,instructions);
    return result;
}

/**
 * @brief function to generate the IFJ26 ord() function caller in IFJcode26
 * @attention this does not generate the function itself, but only its caller! if the function is used, its logic must be added into the resulting IFJcode25 code. You can get its instructions with the gen_ord() function.
 * @param value ord target as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "string@Hello\032World!\010") that contains a string
 * @param index ord index as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "int@4") that contains an int
 * @param return_var string representing the variable to which the function assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_ord(char* value, char* index, char* return_var)
{
    const char* format =
    "PUSHS GF@idx\n"
    "PUSHS GF@str\n"
    "CALL ord\n"
    "POPS GF@result\n";

    size_t size = strlen(format) - 2*3 + strlen(value) + strlen(index) + strlen(return_var) + 1;
    char* result = malloc(size);
    if (result == NULL) return NULL;

    snprintf(result,size,format,index,value,return_var);
    return result;
}

/**
 * @brief function to generate the logic of IFJ26's ord() function as IFJcode26 instructions
 * @return string containing the resulting instructions; or NULL in case of failure; to keep it consistent with the other functions in this file it is also returned as a pointer to memory that should be freed.
 */
char* gen_ord()
{
    const char* instructions =
        "LABEL ord\n"
        "CREATEFRAME\n"
        "PUSHFRAME\n"
        "DEFVAR LF@value\n"
        "DEFVAR LF@index\n"
        "POPS LF@value\n"
        "POPS LF@index\n"
        "DEFVAR LF@result\n"
        "DEFVAR LF@cmp_res\n"
        "LT LF@cmp_res LF@index int@0\n"
        "JUMPIFEQ ord_fail LF@cmp_res bool@true\n"
        "DEFVAR LF@str_len\n"
        "STRLEN LF@str_len LF@value\n"
        "JUMPIFEQ ord_fail LF@str_len int@0\n"
        "LT LF@cmp_res LF@index LF@str_len\n"
        "JUMPIFEQ ord_fail LF@cmp_res bool@false\n"
        "STRI2INT LF@result LF@value LF@index\n"
        "JUMP ord_end\n"
        "LABEL ord_fail\n"
        "MOVE LF@result int@-1\n"
        "LABEL ord_end\n"
        "PUSHS LF@result\n"
        "POPFRAME\n"
        "RETURN\n";
    char* result = malloc(strlen(instructions) + 1);
    if (result == NULL) return NULL;
    strcpy(result,instructions);
    return result;
}

/**
 * @brief function to generate the IFJ26 chr() function in IFJcode26
 * @param value chr argument as a string; either a variable <var> (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "int@4") that contains an int
 * @param return_var string representing the variable to which the function assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* func_chr(char* value, char* return_var)
{
    const char* format =
    "INT2CHAR %s %s\n";

    size_t size = strlen(format) - 2*2 + strlen(return_var) + strlen(value) + 1;
    char* result = malloc(size);
    if (result == NULL) return NULL;

    snprintf(result,size,format,return_var,value);
    return result;


}

char* translate_builtin_function(char* func,char** args)
{
    if(strcmp(func,"print") == 0) return func_print(args[0]);
    else if(strcmp(func,"readLine") == 0) return func_readLine(args[0]);
    else if(strcmp(func,"readInt") == 0) return func_readInt(args[0]);
    else if(strcmp(func,"readDouble") == 0) return func_readDouble(args[0]);
    else if(strcmp(func,"toStr") == 0) return func_toStr(args[0],args[1],args[2]);
    else if(strcmp(func,"toInt") == 0) return func_toInt(args[0],args[1]);
    else if(strcmp(func,"strLength") == 0) return func_strLength(args[0],args[1]);
    else if(strcmp(func,"subStr") == 0) return func_subStr(args[0],args[1],args[2],args[3]);
    else if(strcmp(func,"ord") == 0) return func_ord(args[0],args[1],args[2]);
    else if(strcmp(func,"chr") == 0) return func_chr(args[0],args[1]);
    else return NULL;
}