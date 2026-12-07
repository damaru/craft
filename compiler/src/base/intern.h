#ifndef SC_BASE_INTERN_H
#define SC_BASE_INTERN_H

#include "base.h"

typedef uint32_t Sym;                                     /* 0 = no symbol */
typedef struct Interner Interner;

Interner *intern_new(void);
Sym intern(Interner *in, const char *s, size_t n);
const char *intern_str(const Interner *in, Sym s, size_t *len); /* len may be NULL */
size_t intern_count(const Interner *in);
void intern_free(Interner *in);

#endif
