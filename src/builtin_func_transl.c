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

char* gen_print(char* value)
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

char* gen_read_line(char* return_var)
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

char* gen_read_int_caller(char* return_var)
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

char* gen_read_int()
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

char* gen_read_double_caller(char* return_var)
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

char* gen_read_double()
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

char* gen_to_str(char* value, char* return_var,char* type)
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

char* gen_to_int(char* value, char* return_var)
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

char* gen_str_length(char* value, char* return_var)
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

char* gen_sub_str_caller(char* value,char* start, char* end, char* return_var)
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

char* gen_sub_str()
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

char* gen_ord_caller(char* value, char* index, char* return_var)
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

char* gen_chr(char* value, char* return_var)
{
    const char* format =
    "INT2CHAR %s %s\n";

    size_t size = strlen(format) - 2*2 + strlen(return_var) + strlen(value) + 1;
    char* result = malloc(size);
    if (result == NULL) return NULL;

    snprintf(result,size,format,return_var,value);
    return result;
}