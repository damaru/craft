#ifndef SC_BASE_INTERN_H
#define SC_BASE_INTERN_H

#include "base.h"

typedef uint32_t Sym;                                     /* 0 = no symbol */
typedef struct Interner Interner;

Interner *intern_new(void);
Sym intern(Interner *in, const char *s, size_t n);
const char *intern_str(const Interner *in, Sym s, size_t *len); /* len may be NULL */
/* Lookup a symbol across every live interner, newest first.  Dumps carry a
   body (whose names are Sym values) but no Interner; NULL when no live
   interner has S. */
const char *intern_str_any(Sym s);
size_t intern_count(const Interner *in);
void intern_free(Interner *in);

#endif
