#ifndef SC_DRIVER_INJECT_H
#define SC_DRIVER_INJECT_H

#include "base.h"
#include "diag.h"
#include "lint.h"
#include "srcmap.h"

typedef struct {
    bool lint;
    Severity sev;
    unsigned code;
    LintId id;
    uint32_t off;
    char *msg;
} Inject;

bool inject_parse(const char *spec, Inject *out, char *err, size_t errn);
void inject_apply(Diags *d, FileId f, const Inject *in);
void inject_free(Inject *in);

#endif
