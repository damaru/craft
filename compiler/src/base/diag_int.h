#ifndef SC_BASE_DIAG_INT_H
#define SC_BASE_DIAG_INT_H

#include "diag.h"
#include "lint.h"

/* Private diagnostic representation; included only by diag*.c. */

typedef struct DiagNote {
    Pos at;
    char *msg;
} DiagNote;

typedef struct DiagFix {
    bool set;
    Pos from, to;
    char *repl, *msg;
} DiagFix;

typedef struct Diag {
    Severity sev;
    unsigned code;
    int lint;                 /* -1: coded diagnostic */
    Pos at;
    size_t seq;
    char *msg;
    DiagNote *notes;
    size_t nnotes, capnotes;
    DiagFix fix;
} Diag;

struct Diags {
    const SrcMap *m;
    Diag *v;
    size_t n, cap;
    LintLevel lint[LINT_COUNT];
};

#endif
