/* funcs.h - cinclude translator fixture (M2f f34).

   Function prototypes: variadic, const char *, restrict dropped, an array
   parameter, a function-pointer parameter (untranslated), a `mode` attribute
   (the type it fixes), `__extension__`, a qualified typedef, a `static
   inline` body that is skipped while the function is declared, and a
   declaration whose name the prelude reserves (`free`, Q86). */

#ifndef SC_CINC_FUNCS_H
#define SC_CINC_FUNCS_H

typedef unsigned long size_t;          /* a SafeC primitive of its own: usize */
typedef long my_ptrdiff;               /* a plain typedef */
typedef const int cint_t;              /* a qualified typedef */

__extension__ typedef long long sc_ll_t;   /* `__extension__` is a no-op prefix */
typedef int register_t __attribute__((__mode__(__word__)));   /* mode: c_long */

int printf_like(const char *fmt, ...);
void fill(char *restrict dst, const char *restrict src, size_t n);
int apply(int (*fn)(int, int), int a, int b);   /* function pointer: untranslated */
int sum4(int xs[4], int n);
int mode_fn(register_t r);
int ll_fn(sc_ll_t v);
int cint_fn(cint_t v);
extern int mode_var __attribute__((__mode__(SI)));

static inline int twice(int x) { return x + 2; }

void free(void *p);                    /* a prelude name: skipped unqualified */

#endif
