// builtin_func_transl.h
// IFJ_IAL_compiler, 16.10. 2026
// Authors: Ondrej Absolon (xabsolo00)
// Standard: C99
// Header for builtin_func_transl.c

#ifndef BUILTIN_FUNC_TRANSL_H
#define BUILTIN_FUNC_TRANSL_H

/**
 * @brief function to generate the IFJ26 print() function in IFJcode26
 * @param value print argument as a string; either a variable <var> (formated as
 * e.g., "LF@var_name") or a constant <symb> (formatted as e.g.,
 * "string@Hello\032World!\010") that contains a value of any type; if the
 * source code had value of unit type passed into the function, pass "string@()"
 * into this
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* gen_print(char* value);

/**
 * @brief function to generate the IFJ26 readLine() function in IFJcode26
 * @param return_var string representing the variable to which the function
 * assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* gen_read_line(char* return_var);

/**
 * @brief function to generate the IFJ26 readInt() function caller in IFJcode26
 * @attention this does not generate the function itself, but only its caller!
 * if the function is used, its logic must be added into the resulting IFJcode26
 * code. You can get its instructions with the gen_read_int() function.
 * @param return_var string representing the variable to which the function
 * assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* gen_read_int_caller(char* return_var);

/**
 * @brief function to generate the logic of IFJ26's readInt() function as
 * IFJcode26 instructions
 * @return string containing the resulting instructions; or NULL in case of
 * failure; to keep it consistent with the other functions in this file it is
 * also returned as a pointer to memory that should be freed.
 */
char* gen_read_int(void);

/**
 * @brief function to generate the IFJ26 readDouble() function caller in
 * IFJcode26
 * @attention this does not generate the function itself, but only its caller!
 * if the function is used, its logic must be added into the resulting IFJcode26
 * code. You can get its instructions with the gen_read_double() function.
 * @param return_var string representing the variable to which the function
 * assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* gen_read_double_caller(char* return_var);

/**
 * @brief function to generate the logic of IFJ26's readDouble() function as
 * IFJcode26 instructions
 * @return string containing the resulting instructions; or NULL in case of
 * failure; to keep it consistent with the other functions in this file it is
 * also returned as a pointer to memory that should be freed.
 */
char* gen_read_double(void);

/**
 * @brief function to generate the IFJ26 readBool() function caller in IFJcode26
 * @attention this does not generate the function itself, but only its caller!
 * if the function is used, its logic must be added into the resulting IFJcode26
 * code. You can get its instructions with the gen_read_bool() function.
 * @param return_var string representing the variable to which the function
 * assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* gen_read_bool_caller(char* return_var);

/**
 * @brief function to generate the logic of IFJ26's readBool() function as
 * IFJcode26 instructions
 * @return string containing the resulting instruction; or NULL in case of
 * failure; to keep it consistent with the other functions in this file it is
 * also returned as a pointer to memory that should be freed
 */
char* gen_read_bool(void);

/**
 * @brief function to generate the caller for toStr() functions that are passed
 * a boolean value
 * @attention this does not generate the function itself, but only its caller!
 * if the function is used, its logic must be added into the resulting IFJcode26
 * code. You can get its instructions with the gen_bool_to_str() function.
 * @param var_with_bool toStr argument as a string; either a variable <var>
 * (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g.,
 * "bool@true") that contains a value of type bool
 * @param return_var string representing the variable to which the function
 * assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* gen_bool_to_str_caller(char* var_with_bool, char* return_var);

/**
 * @brief function to generate the IFJ26 toStr() function specifically for
 * booleans
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* gen_bool_to_str(void);
/**
 * @brief function to generate the IFJ26 toStr() function in IFJcode26
 * @attention doesn't cover booleans! for that use gen_bool_to_str()
 * @param value toStr argument as a string; either a variable <var> (formated as
 * e.g., "LF@var_name") or a constant <symb> (formatted as e.g.,
 * "string@Hello\032World!\010") that contains a value of any type (except
 * bool); if the source code had value of unit type passed into the function,
 * pass "string@()" into this
 * @param return_var string representing the variable to which the function
 * assigns its result (formated as e.g., "LF@var_name")
 * @param type string containing the identifier of the variable
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* gen_to_str(char* value, char* return_var, char* type);

/**
 * @brief function to generate the IFJ26 toInt() function in IFJcode26
 * @param value toInt argument as a string; either a variable <var> (formated as
 * e.g., "LF@var_name") or a constant <symb> (formatted as e.g.,
 * "float@0x1.2666666666666p+0") that contains a float
 * @param return_var string representing the variable to which the function
 * assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* gen_to_int(char* value, char* return_var);

/**
 * @brief function to generate the IFJ26 strLength() function in IFJcode26
 * @param value strLenght argument as a string; either a variable <var>
 * (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g.,
 * "string@Hello\032World!\010") that contains a string
 * @param return_var string representing the variable to which the function
 * assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* gen_str_length(char* value, char* return_var);

/**
 * @brief function to generate the IFJ26 subStr() function caller in IFJcode26
 * @attention this does not generate the function itself, but only its caller!
 * if the function is used, its logic must be added into the resulting IFJcode26
 * code. You can get its instructions with the gen_sub_str() function.
 * @param value subStr target as a string; either a variable <var> (formated as
 * e.g., "LF@var_name") or a constant <symb> (formatted as e.g.,
 * "string@Hello\032World!\010") that contains a string
 * @param start subStr starting index as a string; either a variable <var>
 * (formated as e.g., "LF@var_name") or a constant <symb> (formatted as e.g.,
 * "int@4") that contains an int
 * @param end subStr ending index as a string; either a variable <var> (formated
 * as e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "int@4")
 * that contains an int
 * @param return_var string representing the variable to which the function
 * assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* gen_sub_str_caller(char* value, char* start, char* end, char* return_var);

/**
 * @brief function to generate the logic of IFJ26's subStr() function as
 * IFJcode26 instructions
 * @return string containing the resulting instructions; or NULL in case of
 * failure; to keep it consistent with the other functions in this file it is
 * also returned as a pointer to memory that should be freed.
 */
char* gen_sub_str(void);

/**
 * @brief function to generate the IFJ26 ord() function caller in IFJcode26
 * @attention this does not generate the function itself, but only its caller!
 * if the function is used, its logic must be added into the resulting IFJcode26
 * code. You can get its instructions with the gen_ord() function.
 * @param value ord target as a string; either a variable <var> (formated as
 * e.g., "LF@var_name") or a constant <symb> (formatted as e.g.,
 * "string@Hello\032World!\010") that contains a string
 * @param index ord index as a string; either a variable <var> (formated as
 * e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "int@4") that
 * contains an int
 * @param return_var string representing the variable to which the function
 * assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* gen_ord_caller(char* value, char* index, char* return_var);

/**
 * @brief function to generate the logic of IFJ26's ord() function as IFJcode26
 * instructions
 * @return string containing the resulting instructions; or NULL in case of
 * failure; to keep it consistent with the other functions in this file it is
 * also returned as a pointer to memory that should be freed.
 */
char* gen_ord(void);

/**
 * @brief function to generate the IFJ26 chr() function in IFJcode26
 * @param value chr argument as a string; either a variable <var> (formated as
 * e.g., "LF@var_name") or a constant <symb> (formatted as e.g., "int@4") that
 * contains an int
 * @param return_var string representing the variable to which the function
 * assigns its result (formated as e.g., "LF@var_name")
 * @return string containing resulting instructions; or NULL in case of failure.
 */
char* gen_chr(char* value, char* return_var);

#endif  // BUILTIN_FUNC_TRANSL_H
