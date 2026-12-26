#define _POSIX_C_SOURCE 200809L

#include "build_id.h"
#include "options.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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
        fprintf(err, "craft: error: invalid lint %s\n", arg ? arg : "");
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
M2_BOOL(force, force)
M2_BOOL(test_mode, test_mode)
M2_BOOL(trace_io, trace_io)
M2_BOOL(stats, stats)
M2_BOOL(dump_consts, dump_consts)
M2_BOOL(dump_expanded, dump_expanded)
M2_BOOL(dump_sci, dump_sci)
M2_BOOL(dump_craft_c, dump_craft_c)
M2_BOOL(dump_cinclude, dump_cinclude)
M2_BOOL(check, check)   /* `craft --check FILE` == `craft check FILE` */
M2_BOOL(dump_layout_checks, dump_layout_checks)
M2_STR(std_dir, std_dir)
M2_STR(prelude, prelude)
M2_STR(ptr_bits, ptr_bits)

static bool opt_target_key(Options *o, const char *arg, FILE *err) {
    const char *eq = arg ? strchr(arg, '=') : NULL;

    if (!arg || !eq || eq == arg) {
        fprintf(err, "craft: error: --target-key needs K=V\n");
        return false;
    }
    push(&o->target_keys, &o->ntarget_keys, arg);
    return true;
}
M2_STR(stop_after, stop_after)
M2_STR(dump_hir, dump_hir)

/* the generics stage's two golden dumps. */
#define M4_BOOL(name, field) static bool opt_##name(Options *o, const char *a, FILE *e) { \
    return opt_set_bool(o, a, e, offsetof(Options, field)); }

M4_BOOL(dump_reqs, dump_reqs)
M4_BOOL(dump_insts, dump_insts)

/* the checker's three golden dumps. --dump-drops is an alias for
   --explain-drops and sets the same field. */
#define M5_BOOL(name, field) static bool opt_##name(Options *o, const char *a, FILE *e) { \
    return opt_set_bool(o, a, e, offsetof(Options, field)); }

M5_BOOL(dump_sir, dump_sir)
M5_BOOL(explain_drops, explain_drops)
M5_BOOL(dump_facts, dump_facts)

#define M6_STR(name, field) static bool opt_##name(Options *o, const char *a, FILE *e) { \
    return opt_set_str(o, a, e, offsetof(Options, field)); }

#define M6_BOOL(name, field) static bool opt_##name(Options *o, const char *a, FILE *e) { \
    return opt_set_bool(o, a, e, offsetof(Options, field)); }

M6_STR(target, target)
M6_STR(cc, cc)
M6_STR(gc_binding, gc_binding)
M6_STR(thread_binding, thread_binding)
M6_STR(os_binding, os_binding)
M6_STR(math_binding, math_binding)
M6_BOOL(check_target, check_target)
M6_STR(emit_header, emit_header)
M6_STR(test_filter, test_filter)
M6_BOOL(test_list, test_list)
M6_BOOL(test_no_isolate, test_no_isolate)

static bool opt_emit_lib(Options *o, const char *arg, FILE *err) {
    if (!arg || (strcmp(arg, "static") != 0 && strcmp(arg, "shared") != 0)) {
        fprintf(err, "craft: error: --emit-lib needs static or shared\n");
        return false;
    }
    o->emit_lib = arg;
    return true;
}
M6_STR(emit_name, emit_name)
M6_STR(out, out)
M6_STR(out_dir, out_dir)
M6_STR(build_dir, build_dir)
M6_STR(rt_lib, rt_lib)
M6_BOOL(emit_c, emit_c)
M6_BOOL(release, release)
M6_BOOL(freestanding, freestanding)
M6_BOOL(strict_c, strict_c)
M6_BOOL(no_line_directives, no_line_directives)
M6_BOOL(f_disable_boundscheck, f_disable_boundscheck)
M6_BOOL(keep_c, keep_c)
M6_BOOL(emit_only, emit_only)
M6_BOOL(run, run)
M6_BOOL(verbose, verbose)
M6_BOOL(no_cache, no_cache)
M6_BOOL(batch, batch)
M6_BOOL(in_tree_sci, in_tree_sci)
static bool opt_jobs(Options *o, const char *arg, FILE *err) {
    char *end = NULL;
    long v;

    if (!arg || !*arg) {
        fprintf(err, "craft: error: --jobs needs a positive integer\n");
        return false;
    }
    errno = 0;
    v = strtol(arg, &end, 10);
    if (errno != 0 || !end || *end != '\0' || v < 1 || v > 256) {
        fprintf(err, "craft: error: --jobs needs an integer in 1..256\n");
        return false;
    }
    o->jobs = (int)v;
    return true;
}
static bool opt_demangle(Options *o, const char *a, FILE *e) {
    (void)a;
    (void)e;
    o->demangle = true;
    if (!o->cmd)
        o->cmd = "demangle";
    return true;
}
M6_BOOL(link, link)
M6_BOOL(no_link, no_link)
M6_BOOL(fmt_stdin, fmt_stdin)
M6_BOOL(doc_open, doc_open)
M6_BOOL(lsp_stdio, lsp_stdio)
M6_STR(doc_format, doc_format)

static bool opt_cc_flag(Options *o, const char *arg, FILE *err) {
    (void)err;
    push(&o->cc_flags, &o->ncc_flags, arg);
    return true;
}

static bool opt_ld_flag(Options *o, const char *arg, FILE *err) {
    (void)err;
    push(&o->ld_flags, &o->nld_flags, arg);
    return true;
}

static bool opt_restrict(Options *o, const char *arg, FILE *err) {
    if (!arg || (strcmp(arg, "on") != 0 && strcmp(arg, "off") != 0)) {
        fprintf(err, "craft: error: --restrict needs on or off\n");
        return false;
    }
    o->restrict_mode = arg;
    return true;
}

static bool opt_simd(Options *o, const char *arg, FILE *err) {
    if (!arg || (strcmp(arg, "portable") != 0 && strcmp(arg, "vector_size") != 0)) {
        fprintf(err, "craft: error: --simd needs portable or vector_size\n");
        return false;
    }
    o->simd_mode = arg;
    return true;
}

static bool opt_report(Options *o, const char *arg, FILE *err) {
    (void)err;
    o->report = true;
    if (arg)
        o->report_file = arg;
    return true;
}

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

/* A byte count or a step budget is a quantity, not a signed number: `-1`
   used to parse as UINT64_MAX through strtoull and silently mean "no limit"
   (unlimited fuel, no embed limit), and an out-of-range value saturated the
   same way. Both are refused as a usage error, like the other bad values of
   these options. */
static bool opt_u64(const char *arg, uint64_t *out, const char *what, FILE *err) {
    char *end = NULL;
    unsigned long long v;

    if (!arg || !*arg || *arg == '-') {
        fprintf(err, "craft: error: %s needs a non-negative number\n", what);
        return false;
    }
    errno = 0;
    v = strtoull(arg, &end, 10);
    if (!end || *end || errno == ERANGE) {
        fprintf(err, "craft: error: %s needs a non-negative number\n", what);
        return false;
    }
    *out = v;
    return true;
}

static bool opt_fuel(Options *o, const char *arg, FILE *err) {
    return opt_u64(arg, &o->fuel, "--fuel", err);
}

static bool opt_require(Options *o, const char *arg, FILE *err) {
    if (!arg || (strcmp(arg, "proved") != 0 && strcmp(arg, "proved-strict") != 0 &&
                 strcmp(arg, "tested") != 0 && strcmp(arg, "assumed") != 0)) {
        fprintf(err, "craft: error: --require needs proved, proved-strict, tested, or assumed\n");
        return false;
    }
    o->require = arg;
    return true;
}

static bool opt_test_timeout(Options *o, const char *arg, FILE *err) {
    uint64_t v = 0;
    if (!opt_u64(arg, &v, "--test-timeout", err))
        return false;
    if (v == 0) {
        fprintf(err, "craft: error: --test-timeout must be greater than zero\n");
        return false;
    }
    o->test_timeout_ms = v;
    return true;
}

static bool opt_test_seed(Options *o, const char *arg, FILE *err) {
    if (!opt_u64(arg, &o->test_seed, "--test-seed", err))
        return false;
    o->test_seed_set = true;
    return true;
}

static bool opt_test_max_len(Options *o, const char *arg, FILE *err) {
    return opt_u64(arg, &o->test_max_len, "--test-max-len", err);
}

static bool opt_proof_report(Options *o, const char *arg, FILE *err) {
    if (!arg || (strcmp(arg, "text") != 0 && strcmp(arg, "json") != 0)) {
        fprintf(err, "craft: error: --proof-report needs text or json\n");
        return false;
    }
    o->proof_report = arg;
    return true;
}

static bool opt_emit_core(Options *o, const char *arg, FILE *err) {
    (void)err;
    o->emit_core_set = true;
    if (arg)
        o->emit_core = arg;
    return true;
}

static bool opt_judge(Options *o, const char *arg, FILE *err) {
    return opt_set_bool(o, arg, err, offsetof(Options, judge));
}

static bool opt_proof_cache(Options *o, const char *arg, FILE *err) {
    return opt_set_str(o, arg, err, offsetof(Options, proof_cache));
}

static bool opt_dump_core(Options *o, const char *arg, FILE *err) {
    return opt_set_bool(o, arg, err, offsetof(Options, dump_core));
}

static bool opt_ct_eval_depth(Options *o, const char *arg, FILE *err) {
    return opt_u64(arg, &o->ct_eval_depth, "--ct-eval-depth", err);
}

static bool opt_ct_nodes(Options *o, const char *arg, FILE *err) {
    return opt_u64(arg, &o->ct_nodes, "--ct-nodes", err);
}

static bool opt_embed_allow(Options *o, const char *arg, FILE *err) {
    if (!arg || !*arg) {
        fprintf(err, "craft: error: --embed-allow needs a directory\n");
        return false;
    }
    push(&o->embed_allow, &o->nembed_allow, arg);
    return true;
}

static bool opt_embed_max(Options *o, const char *arg, FILE *err) {
    return opt_u64(arg, &o->embed_max, "--embed-max", err);
}

/* ----: --sci-dir is resolved once, at parse time ---- */

/* Lexically normalise P relative to BASE (or from the filesystem root when
   BASE is NULL): collapse repeated slashes, `.` and `..`, and return a
   freshly allocated absolute path. `escaped` (may be NULL) is set when a
   relative P climbs above BASE. There is no filesystem access: the
   directory may not exist yet, and --sci-dir is a placement policy rather
   than a lookup. A path resolved once here is independent of any later
   working-directory view of a path, and the interface writer joins module
   paths onto a stable absolute base. */
static char *resolve_path(const char *base, const char *p, bool *escaped) {
    size_t cap = (base ? strlen(base) : 0) + strlen(p) + 2;
    char **comp = xmalloc(cap * sizeof *comp);
    size_t n = 0, base_n = 0, i, total;
    char *out;
    const char *s;

    if (escaped)
        *escaped = false;
    for (i = 0; i < 2; i++) {
        const char *q = i == 0 ? base : p;

        if (i == 1)
            base_n = n;
        if (!q)
            continue;
        for (s = q; *s;) {
            const char *b;
            size_t len;
            char *c;

            while (*s == '/')
                s++;
            if (!*s)
                break;
            b = s;
            while (*s && *s != '/')
                s++;
            len = (size_t)(s - b);
            if (len == 1 && b[0] == '.')
                continue;
            if (len == 2 && b[0] == '.' && b[1] == '.') {
                if (base != NULL && i == 1 && n <= base_n) {
                    if (escaped)
                        *escaped = true;
                    continue;
                }
                if (n > 0)
                    free(comp[--n]);
                continue;
            }
            c = xmalloc(len + 1);
            memcpy(c, b, len);
            c[len] = 0;
            comp[n++] = c;
        }
    }
    total = n ? 1 : 2;
    for (i = 0; i < n; i++)
        total += strlen(comp[i]) + 1;
    out = xmalloc(total);
    if (n == 0) {
        strcpy(out, "/");
    } else {
        size_t off = 0;

        for (i = 0; i < n; i++) {
            out[off++] = '/';
            memcpy(out + off, comp[i], strlen(comp[i]));
            off += strlen(comp[i]);
        }
        out[off] = 0;
    }
    for (i = 0; i < n; i++)
        free(comp[i]);
    free(comp);
    return out;
}

/* --sci-dir writes every interface below one directory. A relative value
   is anchored to the working directory once, at parse time, so the joins
   in iface_path_for cannot be reinterpreted later; a relative value whose
   `..` components climb above that directory is refused on the existing
   usage-error path (exit 2) instead of escaping the tree it named. An
   absolute value is normalised (`.`/`..` collapsed) but otherwise left as
   the caller wrote it. */
static bool opt_sci_dir(Options *o, const char *arg, FILE *err) {
    char *cwd = NULL, *res;
    bool escaped = false;

    if (!arg || !*arg) {
        fprintf(err, "craft: error: --sci-dir needs a directory\n");
        return false;
    }
    if (arg[0] != '/') {
        cwd = getcwd(NULL, 0);
        if (!cwd) {
            fprintf(err, "craft: error: --sci-dir: cannot determine the "
                    "working directory\n");
            return false;
        }
    }
    res = resolve_path(cwd, arg, &escaped);
    free(cwd);
    if (escaped) {
        fprintf(err, "craft: error: --sci-dir %s is a relative path that "
                "climbs out of the working directory\n", arg);
        free(res);
        return false;
    }
    free((char *)o->sci_dir);
    o->sci_dir = res;
    return true;
}

/* --cache-dir DIR: root of the content-addressed interface cache. Relative
   values are anchored to the working directory like --sci-dir. */
static bool opt_cache_dir(Options *o, const char *arg, FILE *err) {
    char *cwd = NULL, *res;
    bool escaped = false;

    if (!arg || !*arg) {
        fprintf(err, "craft: error: --cache-dir needs a directory\n");
        return false;
    }
    if (arg[0] != '/') {
        cwd = getcwd(NULL, 0);
        if (!cwd) {
            fprintf(err, "craft: error: --cache-dir: cannot determine the "
                    "working directory\n");
            return false;
        }
    }
    res = resolve_path(cwd, arg, &escaped);
    free(cwd);
    if (escaped) {
        fprintf(err, "craft: error: --cache-dir %s is a relative path that "
                "climbs out of the working directory\n", arg);
        free(res);
        return false;
    }
    free((char *)o->cache_dir);
    o->cache_dir = res;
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
    { "--ptr-bits", true, opt_ptr_bits, "override the pointer width (32 or 64)" },
    { "--target-key", true, opt_target_key, "override one target key (K=V; repeatable)" },
    { "--sci-dir", true, opt_sci_dir, "where interfaces are written" },
    { "--cache-dir", true, opt_cache_dir, "root of the content-addressed interface cache" },
    { "--no-cache", false, opt_no_cache, "disable persistent interface cache reads/writes" },
    { "--in-tree-sci", false, opt_in_tree_sci, "write default interfaces beside their sources (legacy layout)" },
    { "--prelude", true, opt_prelude, "override the prelude file" },
    { "-D", true, opt_def, "define a target macro" },
    { "-U", true, opt_undef, "undefine a target macro" },
    { "--fuel", true, opt_fuel, "compile-time fuel budget" },
    { "--ct-eval-depth", true, opt_ct_eval_depth, "maximum nested meta.eval calls (default 32)" },
    { "--ct-nodes", true, opt_ct_nodes, "expansion output node budget per outer expansion" },
    { "--embed-max", true, opt_embed_max, "per-file embed limit in bytes (default 16 MiB)" },
    { "--embed-allow", true, opt_embed_allow, "permit an embed search root (repeatable)" },
    { "--dump-layout-checks", false, opt_dump_layout_checks, "print the compile-time layout checks" },
    { "--check", false, opt_check, "same as the `check` command" },
    { "--batch", false, opt_batch, "check multiple input files in one process" },
    { "--no-rebuild", false, opt_no_rebuild, "do not rebuild a stale interface" },
    { "--force", false, opt_force, "rebuild all units regardless of staleness" },
    { "--test-mode", false, opt_test_mode, "compile tests" },
    { "--trace-io", false, opt_trace_io, "trace file access" },
    { "--stats", false, opt_stats, "print statistics" },
    { "--dump-consts", false, opt_dump_consts, "print the compile-time constants" },
    { "--dump-expanded", false, opt_dump_expanded, "print the expanded items" },
    { "--dump-sci", false, opt_dump_sci, "print the unit's interface to stdout" },
    { "--dump-craft-c", false, opt_dump_craft_c, "print the emitted C sections (includes, foreign prototypes)" },
    { "--dump-cinclude", false, opt_dump_cinclude, "print the unit's cinclude records to stdout" },
    { "--dump-reqs", false, opt_dump_reqs, "print the protocol table of the generics stage to stdout" },
    { "--dump-insts", false, opt_dump_insts, "print the instantiation table of the generics stage to stdout" },
    { "--dump-sir", false, opt_dump_sir, "print the SIR of each function to stdout" },
    { "--explain-drops", false, opt_explain_drops, "list every drop point of every function" },
    { "--dump-drops", false, opt_explain_drops, "alias for --explain-drops" },
    { "--dump-facts", false, opt_dump_facts, "print the fact events of every function (for M7)" },
    { "--stop-after", true, opt_stop_after, "stop after resolve|ct|check|typeck" },
    { "--dump-hir", true, opt_dump_hir, "print the HIR to a file (or -)" },
    { "--target", true, opt_target, "select a target preset or file" },
    { "--cc", true, opt_cc, "the C compiler to run" },
    { "--cc-flag", true, opt_cc_flag, "append a C compiler option (repeatable)" },
    { "--gc-binding", true, opt_gc_binding, "select the GC binding" },
    { "--thread-binding", true, opt_thread_binding, "select the thread binding" },
    { "--os-binding", true, opt_os_binding, "select the OS binding" },
    { "--math-binding", true, opt_math_binding, "select the math binding" },
    { "--check-target", false, opt_check_target, "verify unit capabilities against the target configuration" },
    { "--emit-lib", true, opt_emit_lib, "emit a static or shared library (static|shared)" },
    { "--emit-header", true, opt_emit_header, "emit a C99/C++ FFI header for exported C symbols" },
    { "--filter", true, opt_test_filter, "run only tests whose name contains SUBSTR" },
    { "--list", false, opt_test_list, "list tests without running them" },
    { "--no-isolate", false, opt_test_no_isolate, "run tests in-process without fork isolation" },
    { "--test-timeout", true, opt_test_timeout, "per-test timeout in milliseconds for `craft test`" },
    { "--emit", true, opt_emit_name, "select the code emitter" },
    { "--emit-c", false, opt_emit_c, "emit C and keep it" },
    { "--emit-only", false, opt_emit_only, "write the generated C without invoking the C compiler" },
    { "--release", false, opt_release, "optimize emitted C (-O2) and disable debug assertions" },
    { "--freestanding", false, opt_freestanding, "target has no hosted C library (HOSTED is false)" },
    { "--restrict", true, opt_restrict, "restrict=on|off" },
    { "--simd", true, opt_simd, "simd=portable|vector_size" },
    { "--strict-c", false, opt_strict_c, "check emitted C strictly" },
    { "-o", true, opt_out, "write the result to FILE" },
    { "--out", true, opt_out, "write the result to FILE (or the doc output directory)" },
    { "--stdin", false, opt_fmt_stdin, "read source from stdin and write the formatted result to stdout" },
    { "--format", true, opt_doc_format, "documentation format: html|md" },
    { "--open", false, opt_doc_open, "open generated documentation" },
    { "--stdio", false, opt_lsp_stdio, "communicate over stdio (the language server transport)" },
    { "--out-dir", true, opt_out_dir, "directory for generated C; for build the same control as --build-dir" },
    { "--build-dir", true, opt_build_dir, "build directory" },
    { "-j", true, opt_jobs, "parallel unit builds (1..256; default 1)" },
    { "--jobs", true, opt_jobs, "parallel unit builds (1..256; default 1)" },
    { "--rt-lib", true, opt_rt_lib, "runtime library directory" },
    { "--ld-flag", true, opt_ld_flag, "append a linker option (repeatable)" },
    { "--link", false, opt_link, "link the result" },
    { "--no-link", false, opt_no_link, "do not link" },
    { "--no-line-directives", false, opt_no_line_directives, "omit #line directives" },
    { "--f-disable-boundscheck", false, opt_f_disable_boundscheck, "omit bounds checks" },
    { "--report", false, opt_report, "write a build report (--report[=FILE])" },
    { "--keep-c", false, opt_keep_c, "keep generated C" },
    { "--run", false, opt_run, "build, then run the produced binary" },
    { "-v", false, opt_verbose, "print the generated C path" },
    { "--verbose", false, opt_verbose, "print the generated C path" },
    { "--demangle", false, opt_demangle, "demangle names on stdin or arguments" },
    /* proof */
    { "--require", true, opt_require, "proof gate level: proved|tested|assumed" },
    { "--test-seed", true, opt_test_seed, "base seed for `by test` generator" },
    { "--test-max-len", true, opt_test_max_len, "max slice/str length for `by test` generator" },
    { "--proof-report", true, opt_proof_report, "proof report format: text|json" },
    { "--emit-core", false, opt_emit_core, "emit core proof file (--emit-core[=FILE])" },
    { "--judge", false, opt_judge, "run standalone judge verifier on emitted core" },
    { "--proof-cache", true, opt_proof_cache, "directory for content-addressed proof/test cache" },
    { "--dump-core", false, opt_dump_core, "dump Core IR for proofs/laws to stdout" },
    { NULL, false, NULL, NULL },
};

/* `--name=value` is accepted for every option that takes an argument; a
   boolean option written with `=` is still unknown. */
static const OptRow *row_named(const OptRow *table, const char *a, size_t n) {
    for (const OptRow *r = table; r->name; r++)
        if (strlen(r->name) == n && strncmp(r->name, a, n) == 0)
            return r;
    return NULL;
}

int options_parse(Options *o, int argc, char **argv, FILE *err) {
    memset(o, 0, sizeof *o);
    o->jobs = 1;
    /* paths_find looks for the toolchain root beside the running binary
       when it has the path the user invoked; without it the search falls back
       to /proc/self/exe and then to the working directory, which is why
       `build` (the only command that passed NULL) could not find the tree it
       was started from on a host without /proc (D-sema). */
    o->argv0 = argc > 0 ? argv[0] : NULL;
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];

        if (a[0] == '-' && a[1] != 0) {
            const OptRow *row = NULL;
            const char *arg = NULL;
            const char *eq = strchr(a, '=');

            if (eq) {
                row = row_named(opt_table, a, (size_t)(eq - a));
                if (row && (row->takes_arg ||
                            strcmp(row->name, "--report") == 0))
                    arg = eq + 1;
                else
                    row = NULL;
            }
            if (!row) {
                for (const OptRow *r = opt_table; r->name; r++)
                    if (strcmp(r->name, a) == 0) {
                        row = r;
                        break;
                    }
            }
            if (!row && a[0] == '-' && a[1] == 'j' && a[2] != '\0') {
                row = row_named(opt_table, "-j", 2);
                arg = a + 2;
            }
            if (!row) {
                fprintf(err, "craft: error: unknown option %s\n", a);
                return 2;
            }
            if (!arg && row->takes_arg) {
                if (i + 1 >= argc) {
                    fprintf(err, "craft: error: %s needs an argument\n", a);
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
    /* --out-dir was parsed into Options.out_dir and read by no
       command at all, so `build --emit-only --emit-c --out-dir DIR` wrote
       ./build/FILE.c and never created DIR (the spelling is documented, so a
       silent no-op is worse than either honouring it or refusing it). It is
       now the directory the emitted C goes to, which is the same directory
       --build-dir names: `build` writes FILE.c there and, in a multi-unit
       build, the objects and the shared header beside it, so one run has one
       output directory and not two. Naming both with different values is
       ambiguous rather than "last one wins" and is a usage error (exit 2),
       which is what the silent ignore used to hide. */
    if (o->out_dir != NULL && o->out_dir[0] != 0) {
        if (o->build_dir == NULL || o->build_dir[0] == 0)
            o->build_dir = o->out_dir;
        else if (strcmp(o->out_dir, o->build_dir) != 0) {
            fprintf(err, "craft: error: --out-dir %s and --build-dir %s name "
                    "different directories; --out-dir is where the generated "
                    "C goes for `build`, so give one of them\n",
                    o->out_dir, o->build_dir);
            return 2;
        }
    }
    if (!o->in_tree_sci) {
        const char *env = getenv("CRAFT_IN_TREE_SCI");
        if (env && *env)
            o->in_tree_sci = true;
    }
    if (!o->cache_dir && !o->in_tree_sci) {
        const char *env = getenv("CRAFT_CACHE_DIR");
        char *raw = NULL;

        if (env && *env) {
            raw = strdup(env);
        } else {
            const char *xdg = getenv("XDG_CACHE_HOME");
            if (xdg && *xdg) {
                size_t n = strlen(xdg) + 7;
                raw = xmalloc(n);
                snprintf(raw, n, "%s/craft", xdg);
            } else {
                const char *home = getenv("HOME");
                if (home && *home) {
                    size_t n = strlen(home) + 17;
                    raw = xmalloc(n);
                    snprintf(raw, n, "%s/.cache/craft", home);
                }
            }
        }
        if (raw) {
            if (raw[0] == '/') {
                o->cache_dir = raw;
            } else {
                char *cwd = getcwd(NULL, 0);
                if (!cwd) {
                    free(raw);
                } else {
                    bool escaped = false;
                    char *res = resolve_path(cwd, raw, &escaped);
                    free(cwd);
                    free(raw);
                    if (escaped) {
                        fprintf(err, "craft: error: cache directory climbs "
                                "out of the working directory\n");
                        free(res);
                        return 2;
                    }
                    o->cache_dir = res;
                }
            }
        }
    }
    return 0;
}

void options_usage(FILE *out) {
    fprintf(out, "usage: craft [OPTIONS] [COMMAND] FILE.craft...\n\n");
    fprintf(out, "commands:");
    for (const Cmd *c = NULL; (c = cmd_next(c)) != NULL;)
        fprintf(out, " %s", c->name);
    fprintf(out, "\n\noptions:\n");
    for (const OptRow *r = opt_table; r->name; r++)
        fprintf(out, "  %-16s %s\n", r->name, r->help);
    fprintf(out, "\nversion: craft %s\n", sc_compiler_build_id);
}

void options_free(Options *o) {
    free(o->files);
    free(o->inject);
    free(o->incdirs);
    free(o->defs);
    free(o->undefs);
    free(o->embed_allow);
    free(o->cc_flags);
    free(o->ld_flags);
    free(o->target_keys);
    free((char *)o->sci_dir);
    free((char *)o->cache_dir);
    o->files = NULL;
    o->inject = NULL;
    o->incdirs = NULL;
    o->defs = NULL;
    o->undefs = NULL;
    o->embed_allow = NULL;
    o->cc_flags = NULL;
    o->ld_flags = NULL;
    o->target_keys = NULL;
    o->sci_dir = NULL;
    o->cache_dir = NULL;
    o->nfiles = o->ninject = 0;
    o->nincdirs = o->ndefs = o->nundefs = 0;
    o->nembed_allow = 0;
    o->ncc_flags = o->nld_flags = 0;
    o->ntarget_keys = 0;
}
