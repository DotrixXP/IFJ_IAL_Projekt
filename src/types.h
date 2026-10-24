// types.h
// IFJ_IAL_compiler, 23. 10. 2026
// Authors: Michal Knop (xknopmi00)
// Standard: C99
// Data types for ast, parser and codegen

#ifndef TYPES_H
#define TYPES_H

typedef enum {
  TYPE_UNKNOWN,
  TYPE_INT,
  TYPE_DOUBLE,
  TYPE_STRING,
  TYPE_UNIT,
  TYPE_BOOL
} DataType;

#endif  // TYPES_H
