/* preproc.h - cinclude translator fixture (M2f f34).

   Preprocessor settings change what is translated: -D/-U select the
   declarations, a quoted include resolves against this header's own
   directory, and an unknown name in specifier position is a named skip
   rather than an implicit `int` (ISS-214). */

#ifndef SC_CINC_PREPROC_H
#define SC_CINC_PREPROC_H

#include "basic.h"

#ifdef CINC_WITH_EXTRA
int cinc_extra(void);
#else
int cinc_plain(void);
#endif

#ifndef CINC_SKIP_THIS
int cinc_present(void);
#endif

#if CINC_LEVEL > 1
int cinc_high(void);
#endif

#define CINC_DEFINED_BY_H 7
typedef unknown_type_t cinc_unknown_t;  /* named skip: no implicit int */
unknown_bare_t cinc_unknown_var;        /* not a declaration at all */

int cinc_use(int v);

#endif
