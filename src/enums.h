// enums.h
// IFJ_IAL_compiler, 14.10. 2026
// Authors: Matej Stanicek (xstanim00)
// Standard: C99
// Header for enums

#ifndef ENUMS_H__
#define ENUMS_H__

typedef enum {
    ERR_LEXICAL_ANALYSIS = 1,
    ERR_SYNTAX_ANALYSIS = 2,
    ERR_SEMANTIC_UNDEFINED = 3,
    ERR_SEMANTIC_REDEFINE = 4,
    ERR_SEMANTIC_ARGUMENTS = 5,
    ERR_SEMANTIC_TYPE = 6,
    ERR_SEMANTIC_CONSTANT = 7,
    ERR_SEMANTIC_OTHER = 10,
    ERR_INTERNAL = 99
} ErrorEnum;

#endif // ENUMS_H__
