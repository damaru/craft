#ifndef SC_BASE_DIAG_H
#define SC_BASE_DIAG_H

#include "base.h"
#include "srcmap.h"

typedef enum { SEV_ERROR, SEV_WARNING, SEV_NOTE } Severity;
typedef struct Diags Diags;

Diags *diags_new(const SrcMap *m);
void diag_add(Diags *d, Severity sev, unsigned code, Pos at, const char *fmt, ...);
size_t diags_count(const Diags *d, Severity sev);
void diags_print(Diags *d, FILE *out, bool json);         /* sorts, then prints */
void diags_free(Diags *d);

#endif
