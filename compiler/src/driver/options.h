#ifndef SC_DRIVER_OPTIONS_H
#define SC_DRIVER_OPTIONS_H

#include "base.h"
#include "lint.h"

typedef struct {
    const char *argv0;                       /* the program's own path, for exe-relative lookup */
    const char *cmd;                         /* a command name of cmd_table, or NULL (= "compile") */
    const char **files; size_t nfiles;
    const char **inject; size_t ninject;     /* --inject-diag specs */
    bool json, help, version, list_lints;
    bool lint_set[LINT_COUNT]; LintLevel lint[LINT_COUNT];
    /* parser */
    bool parse_only, dump_ast, dump_tokens, compiler_unit, eager, ids, spans;
    /* sema */
    const char **incdirs; size_t nincdirs;
    const char *std_dir, *sci_dir, *prelude;
    const char *cache_dir;                   /* explicit --cache-dir / CRAFT_CACHE_DIR */
    const char *root_dir;                    /* canonical project root for module rel identities */
    const char *ptr_bits;
    const char **target_keys; size_t ntarget_keys;   /* --target-key=K=V overrides */
    const char **defs; size_t ndefs;
    const char **undefs; size_t nundefs;
    const char *stop_after;
    const char *dump_hir;
    uint64_t fuel;
    uint64_t ct_eval_depth, ct_nodes;                 /* --ct-eval-depth, --ct-nodes */
    const char **embed_allow; size_t nembed_allow;   /* --embed-allow, repeatable */
    uint64_t embed_max;                              /* --embed-max bytes, 0 = default */
    bool dump_layout_checks;
    bool no_rebuild, force, test_mode, trace_io, stats, dump_consts, dump_expanded, dump_sci;
    bool no_cache;
    bool in_tree_sci;
    bool dump_craft_c, dump_cinclude;
    bool check;   /* --check: the `check` command without naming it */
    bool batch;   /* --batch: check multiple files in one process */
    /* generics */
    bool dump_reqs, dump_insts;             /* --dump-reqs, --dump-insts: the generics stage's golden dumps */
    /* borrowck */
    bool dump_sir, explain_drops, dump_facts;   /* --dump-sir, --explain-drops/--dump-drops, --dump-facts: the checker's dumps */
    /* lower */
    const char *target;
    const char *cc;
    const char **cc_flags; size_t ncc_flags;
    const char *gc_binding, *thread_binding, *os_binding, *math_binding;
    const char *emit_name, *simd_mode, *restrict_mode;
    bool emit_c, release, freestanding, strict_c, no_line_directives, f_disable_boundscheck, keep_c, demangle;
    /* the craft build driver */
    bool emit_only, run, verbose;
    int jobs;                    /* --jobs/-j: parallel unit builds (default 1) */
    /* developer tooling */
    bool fmt_stdin, doc_open, lsp_stdio;
    const char *doc_format;
    const char *out, *out_dir, *build_dir, *rt_lib;
    const char **ld_flags; size_t nld_flags;
    bool link, no_link;
    bool report; const char *report_file;
    /* link */
    bool check_target;
    const char *emit_lib;        /* --emit-lib=static|shared */
    const char *emit_header;     /* --emit-header=PATH */
    /* dyn */
    const char *test_filter;     /* --filter=SUBSTR */
    bool test_list;              /* --list */
    bool test_no_isolate;        /* --no-isolate */
    uint64_t test_timeout_ms;    /* --test-timeout=MS (0 = no limit) */
    /* proof */
    const char *require;         /* --require=proved|tested|assumed */
    uint64_t test_seed;          /* --test-seed=N */
    bool test_seed_set;
    uint64_t test_max_len;       /* --test-max-len=M */
    const char *proof_report;    /* --proof-report=text|json */
    const char *emit_core;       /* --emit-core[=FILE] */
    bool emit_core_set;
    const char *proof_cache;     /* --proof-cache=DIR */
    bool judge, dump_core;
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
