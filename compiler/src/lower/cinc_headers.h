#ifndef SC_LOWER_CINC_HEADERS_H
#define SC_LOWER_CINC_HEADERS_H

#include "base.h"

typedef struct Sema Sema;

/* The C headers the cinclude slice supports, derived from the `// header:`
   comments in prelude/c99.craft (the table is the only declaration of them). */
typedef struct CincHeaderSet { const char **v; uint32_t n; } CincHeaderSet;

/* The derived set, built once per Sema/prelude unit and cached.  Never NULL;
   the set is empty when c99.craft is not loaded. */
const CincHeaderSet *cinc_headers(Sema *s);

bool cinc_header_supported(Sema *s, const char *name);

#endif
