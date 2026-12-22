/* basic.h - cinclude translator fixture (M2f f34).

   Typedef names (Q74), the §13.2 primitive mapping, array and pointer
   typedefs, and a few ordinary prototypes.  Every name here has a Craft
   translation; nothing in this header is opaque, untranslated or a prelude
   name. */

#ifndef SC_CINC_BASIC_H
#define SC_CINC_BASIC_H

typedef int my_int;                    /* typedef name kept: my_int = c_int */
typedef unsigned long my_ulong;
typedef my_int my_int_alias;           /* typedef of a typedef */
typedef int int4[4];                   /* array typedef: int4 = [4]c_int */
typedef const char *cstr_t;            /* pointer to const c_char */
typedef double (*binop_fn)(double, double);   /* function pointer: untranslated */

typedef struct Pair Pair;              /* a typedef of a forward tag (tags.h) */

int add(int a, int b);
double scale(double v, float s);       /* f64 result, f32 parameter */
const char *greet(const char *who);    /* ptr const c_char result/parameter */
int count(int xs[4], int n);           /* an array parameter is a pointer */

#endif
