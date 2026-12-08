#ifndef SC_DRIVER_SESSION_H
#define SC_DRIVER_SESSION_H

#include "arena.h"
#include "diag.h"
#include "intern.h"
#include "options.h"
#include "srcmap.h"

typedef struct {
    const Options *opt;
    Arena *arena;
    Interner *in;
    SrcMap *map;
    Diags *diags;
} Session;

Session *sess_new(const Options *opt);      /* applies opt->lint overrides to diags */
bool sess_load(Session *s, const char *path, FileId *out);   /* false: message printed on stderr */
void sess_free(Session *s);

#endif
