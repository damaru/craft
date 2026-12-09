#include "options.h"

#include <stdlib.h>
#include <string.h>

#include "cmds.h"
#include "version.h"

static bool opt_set_bool_at(Options *o, size_t off) {
    *(bool *)((char *)o + off) = true;
    return true;
}

bool opt_set_bool(Options *o, const char *arg, FILE *err, size_t off) {
    (void)arg;
    (void)err;
    return opt_set_bool_at(o, off);
}

bool opt_set_str(Options *o, const char *arg, FILE *err, size_t off) {
    (void)err;
    *(const char **)((char *)o + off) = arg;
    return true;
}

static bool opt_json(Options *o, const char *a, FILE *e) {
    return opt_set_bool(o, a, e, offsetof(Options, json));
}

static bool opt_help(Options *o, const char *a, FILE *e) {
    return opt_set_bool(o, a, e, offsetof(Options, help));
}

static bool opt_version(Options *o, const char *a, FILE *e) {
    return opt_set_bool(o, a, e, offsetof(Options, version));
}

static bool opt_list_lints(Options *o, const char *a, FILE *e) {
    return opt_set_bool(o, a, e, offsetof(Options, list_lints));
}

static bool opt_lint(Options *o, const char *arg, FILE *err) {
    LintId id;
    LintLevel lv;

    if (!arg || !lint_parse(arg, &id, &lv)) {
        fprintf(err, "safec: error: invalid lint %s\n", arg ? arg : "");
        return false;
    }
    o->lint[id] = lv;
    o->lint_set[id] = true;
    return true;
}

static void push(const char ***v, size_t *n, const char *s) {
    *v = xrealloc(*v, (*n + 1) * sizeof **v);
    (*v)[(*n)++] = s;
}

static bool opt_inject(Options *o, const char *arg, FILE *err) {
    (void)err;
    push(&o->inject, &o->ninject, arg);
    return true;
}

#define M1_BOOL(name, field) static bool opt_##name(Options *o, const char *a, FILE *e) { \
    return opt_set_bool(o, a, e, offsetof(Options, field)); }

M1_BOOL(parse_only, parse_only)
M1_BOOL(dump_ast, dump_ast)
M1_BOOL(dump_tokens, dump_tokens)
M1_BOOL(compiler_unit, compiler_unit)
M1_BOOL(eager, eager)
M1_BOOL(ids, ids)
M1_BOOL(spans, spans)

#define M2_STR(name, field) static bool opt_##name(Options *o, const char *a, FILE *e) { \
    return opt_set_str(o, a, e, offsetof(Options, field)); }

#define M2_BOOL(name, field) static bool opt_##name(Options *o, const char *a, FILE *e) { \
    return opt_set_bool(o, a, e, offsetof(Options, field)); }

M2_BOOL(no_rebuild, no_rebuild)
M2_BOOL(test_mode, test_mode)
M2_BOOL(trace_io, trace_io)
M2_BOOL(stats, stats)
M2_BOOL(dump_consts, dump_consts)
M2_BOOL(dump_expanded, dump_expanded)
M2_STR(std_dir, std_dir)
M2_STR(sci_dir, sci_dir)
M2_STR(prelude, prelude)
M2_STR(stop_after, stop_after)
M2_STR(dump_hir, dump_hir)

static bool opt_incdir(Options *o, const char *arg, FILE *err) {
    (void)err;
    push(&o->incdirs, &o->nincdirs, arg);
    return true;
}

static bool opt_def(Options *o, const char *arg, FILE *err) {
    (void)err;
    push(&o->defs, &o->ndefs, arg);
    return true;
}

static bool opt_undef(Options *o, const char *arg, FILE *err) {
    (void)err;
    push(&o->undefs, &o->nundefs, arg);
    return true;
}

static bool opt_fuel(Options *o, const char *arg, FILE *err) {
    char *end = NULL;
    unsigned long long v = strtoull(arg ? arg : "", &end, 10);

    if (!arg || !*arg || (end && *end)) {
        fprintf(err, "safec: error: --fuel needs a number\n");
        return false;
    }
    o->fuel = v;
    return true;
}

static const OptRow opt_table[] = {
    { "--version", false, opt_version, "print the version and exit" },
    { "--help", false, opt_help, "print this help and exit" },
    { "--list-lints", false, opt_list_lints, "print each lint and its level" },
    { "--json", false, opt_json, "write diagnostics as NDJSON on stdout" },
    { "--lint", true, opt_lint, "set a lint level: NAME=LEVEL" },
    { "--inject-diag", true, opt_inject, "add a diagnostic at an offset (testing)" },
    { "--parse-only", false, opt_parse_only, "stop after parsing" },
    { "--dump-ast", false, opt_dump_ast, "print the AST after parsing" },
    { "--dump-tokens", false, opt_dump_tokens, "print the token stream" },
    { "--compiler-unit", false, opt_compiler_unit, "allow intrinsic declarations" },
    { "--eager", false, opt_eager, "parse when-branches eagerly" },
    { "--ids", false, opt_ids, "include node ids in ast dumps" },
    { "--spans", false, opt_spans, "include spans in ast dumps" },
    { "-I", true, opt_incdir, "add a module search directory" },
    { "--std-dir", true, opt_std_dir, "the toolchain std directory" },
    { "--sci-dir", true, opt_sci_dir, "where interfaces are written" },
    { "--prelude", true, opt_prelude, "override the prelude file" },
    { "-D", true, opt_def, "define a target macro" },
    { "-U", true, opt_undef, "undefine a target macro" },
    { "--fuel", true, opt_fuel, "compile-time fuel budget" },
    { "--no-rebuild", false, opt_no_rebuild, "do not rebuild a stale interface" },
    { "--test-mode", false, opt_test_mode, "compile tests" },
    { "--trace-io", false, opt_trace_io, "trace file access" },
    { "--stats", false, opt_stats, "print statistics" },
    { "--dump-consts", false, opt_dump_consts, "print the compile-time constants" },
    { "--dump-expanded", false, opt_dump_expanded, "print the expanded items" },
    { "--stop-after", true, opt_stop_after, "stop after resolve|ct|check" },
    { "--dump-hir", true, opt_dump_hir, "print the HIR to a file (or -)" },
    { NULL, false, NULL, NULL },
};

int options_parse(Options *o, int argc, char **argv, FILE *err) {
    memset(o, 0, sizeof *o);
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];

        if (a[0] == '-' && a[1] != 0) {
            const OptRow *row = NULL;
            const char *arg = NULL;

            for (const OptRow *r = opt_table; r->name; r++)
                if (strcmp(r->name, a) == 0) {
                    row = r;
                    break;
                }
            if (!row) {
                fprintf(err, "safec: error: unknown option %s\n", a);
                return 2;
            }
            if (row->takes_arg) {
                if (i + 1 >= argc) {
                    fprintf(err, "safec: error: %s needs an argument\n", a);
                    return 2;
                }
                arg = argv[++i];
            }
            if (!row->fn(o, arg, err))
                return 2;
        } else if (!o->cmd && cmd_find(a)) {
            o->cmd = a;
        } else {
            push(&o->files, &o->nfiles, a);
        }
    }
    return 0;
}

void options_usage(FILE *out) {
    fprintf(out, "usage: safec [OPTIONS] [COMMAND] FILE.sc...\n\n");
    fprintf(out, "commands:");
    for (const Cmd *c = NULL; (c = cmd_next(c)) != NULL;)
        fprintf(out, " %s", c->name);
    fprintf(out, "\n\noptions:\n");
    for (const OptRow *r = opt_table; r->name; r++)
        fprintf(out, "  %-16s %s\n", r->name, r->help);
    fprintf(out, "\nversion: safec %s\n", SAFEC_VERSION);
}

void options_free(Options *o) {
    free(o->files);
    free(o->inject);
    free(o->incdirs);
    free(o->defs);
    free(o->undefs);
    o->files = NULL;
    o->inject = NULL;
    o->incdirs = NULL;
    o->defs = NULL;
    o->undefs = NULL;
    o->nfiles = o->ninject = 0;
    o->nincdirs = o->ndefs = o->nundefs = 0;
}
