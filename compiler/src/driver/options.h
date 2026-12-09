#ifndef SC_DRIVER_OPTIONS_H
#define SC_DRIVER_OPTIONS_H

#include "base.h"
#include "lint.h"

typedef struct {
    const char *cmd;                         /* a command name of cmd_table, or NULL (= "compile") */
    const char **files; size_t nfiles;
    const char **inject; size_t ninject;     /* --inject-diag specs */
    bool json, help, version, list_lints;
    bool lint_set[LINT_COUNT]; LintLevel lint[LINT_COUNT];
    /* M1 */
    bool parse_only, dump_ast, dump_tokens, compiler_unit, eager, ids, spans;
    /* M2 */
    const char **incdirs; size_t nincdirs;
    const char *std_dir, *sci_dir, *prelude;
    const char **defs; size_t ndefs;
    const char **undefs; size_t nundefs;
    const char *stop_after;
    const char *dump_hir;
    uint64_t fuel;
    bool no_rebuild, test_mode, trace_io, stats, dump_consts, dump_expanded;
} Options;

typedef bool (*OptFn)(Options *o, const char *arg, FILE *err);   /* false: usage error, message on err */
typedef struct { const char *name; bool takes_arg; OptFn fn; const char *help; } OptRow;

int options_parse(Options *o, int argc, char **argv, FILE *err);   /* 0 ok; 2 usage error, message already on err */
void options_usage(FILE *out);
void options_free(Options *o);

/* Generic handlers for plain flags; a per-row wrapper passes the offset. */
bool opt_set_bool(Options *o, const char *arg, FILE *err, size_t off);
bool opt_set_str(Options *o, const char *arg, FILE *err, size_t off);

#endif
