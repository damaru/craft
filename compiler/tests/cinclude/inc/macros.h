/* macros.h - cinclude translator fixture (M2f f34).

   Q67 object-like macros by the form of their full expansion: integer
   constant expressions, a character constant, an enum-valued expression, a
   string literal, float constants (folded by ct_fold_float when used), and
   the forms that are not translated (function-like, run-time value, empty,
   long double). */

#ifndef SC_CINC_MACROS_H
#define SC_CINC_MACROS_H

#include "enums.h"                     /* DIR_UP for CINC_ENUM */

#define CINC_INT 42
#define CINC_NEG (-7)
#define CINC_HEX 0x10UL
#define CINC_CHAR 'A'
#define CINC_ENUM DIR_UP
#define CINC_SUM (1 + 2 * 3)
#define CINC_MACRO_OF_MACRO (CINC_INT + 1)
#define CINC_CAST ((unsigned int)0xffffffff)

#define CINC_STRING "hello"
#define CINC_JOINED "a" "b"

#define CINC_FLOAT 1.5
#define CINC_FLOAT32 0.5f
#define CINC_FLOAT_EXPR (1.0 / 4.0)

#define CINC_EMPTY
#define CINC_FUNC(x) ((x) + 1)
#define CINC_RUNTIME (cinc_extern_var + 1)
#define CINC_LONG_DOUBLE 1.0L

extern int cinc_extern_var;            /* a foreign variable */

#endif
