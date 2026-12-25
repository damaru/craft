#include "cmd_sema.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "ct/ct.h"
#include "ct/value.h"
#include "diag.h"
#include "driver/build.h"
#include "driver/ccdrv.h"
#include "driver/ccerr.h"
#include "driver/link.h"
#include "driver/paths.h"
#include "driver/sumry.h"
#include "driver/report.h"
#include "target.h"
#include "driver/target.h"
#include "cmds.h"
#include "lower/ctype.h"
#include "lower/cwriter.h"
#include "lower/emit.h"
#include "options.h"
#include "sema/fsutil.h"
#include "sema/gen_hir.h"
#include "sema/modules.h"
#include "sema/prelude.h"
#include "sema/resolve.h"
#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/tcfg.h"
#include "sema/typeck.h"
#include "session.h"

static char *dup_str(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);

    memcpy(p, s, n);
    return p;
}

/* One unit of a multi-unit build: its HIR, the name it is known by (and
   emits as) in the build directory, the writer that emitted it, and the C and
   object paths compile_units fills in. */
typedef struct BUnit {
    const HirUnit *u;
    const char *name;
    Cw *w;
    char *cpath;
    char *opath;
} BUnit;

/* The unit name: the source basename without its extension. */
static char *unit_name(const char *path) {
    const char *base = strrchr(path, '/');
    char *name;

    base = base ? base + 1 : path;
    name = dup_str(base);
    {
        char *dot = strrchr(name, '.');

        if (dot && dot != name)
            *dot = 0;
    }
    return name;
}

/* A unit's name is a file name in the build directory ("<name>.c",
   "<name>.o"), and the shared header keys each unit's type and prototype
   sections under it too, so two units must never share one. The basename
   alone does not: `a/util.craft` and `b/util.craft` both wanted `util`, so the
   second unit overwrote the first unit's C and the link then reported an
   unrelated duplicate/undefined symbol (D-typeck). A clash is settled by the
   parent directory's name, and a numeric suffix after that. */
static bool name_taken(const BUnit *jobs, uint32_t n, const char *name) {
    for (uint32_t i = 0; i < n; i++)
        if (strcmp(jobs[i].name, name) == 0)
            return true;
    return false;
}

/* "<dirname>_<stem>", with every character that is not alphanumeric replaced
   so the result is usable as a file name component. */
static char *name_with_dir(const char *path, const char *stem) {
    const char *base = strrchr(path, '/');
    const char *start;
    size_t dn = 0, sn = strlen(stem);
    char *name;

    if (!base || base == path)
        return NULL;
    start = base;
    while (start > path && start[-1] != '/')
        start--;
    dn = (size_t)(base - start);
    name = xmalloc(dn + sn + 2);
    for (size_t i = 0; i < dn; i++) {
        unsigned char c = (unsigned char)start[i];

        name[i] = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
                  (c >= 'A' && c <= 'Z') ? (char)c : '_';
    }
    name[dn] = '_';
    memcpy(name + dn + 1, stem, sn + 1);
    return name;
}

/* The name for `path` (whose basename stem is `stem`) that no unit in
   jobs[0..n) has: the plain stem when it is free, else the directory-qualified
   form, else that form with a numeric suffix. */
static char *unique_unit_name(const BUnit *jobs, uint32_t n, const char *path,
                              const char *stem) {
    char *alt, *name;
    size_t cap;
    unsigned k;

    if (!name_taken(jobs, n, stem))
        return dup_str(stem);
    alt = name_with_dir(path, stem);
    if (!alt) {
        alt = dup_str(stem);
    }
    cap = strlen(alt) + 16;
    name = xmalloc(cap);
    for (k = 1;; k++) {
        if (k == 1 && !name_taken(jobs, n, alt))
            snprintf(name, cap, "%s", alt);
        else
            snprintf(name, cap, "%s_%u", alt, k == 1 ? 2u : k);
        if (!name_taken(jobs, n, name))
            break;
    }
    free(alt);
    return name;
}

/* A user unit is anything the user wrote, plus a toolchain std unit that
   carries run-time definitions. The main unit is passed separately, and the
   compiler-provided interface-only units are not linked. */
static bool user_unit(const HirUnit *u, const HirUnit *main) {
    if (!u || u == main)
        return false;
    if (!unit_is_compiler_provided(u) && !unit_in_std_dir(u))
        return true;
    return unit_in_std_dir(u) && lv_unit_has_runtime_defs(u);
}

static int front_end(Sema *sema, const char *path, HirUnit **out) {
    HirUnit *u;
    int rc;

    u = sema_load_main(sema, path);
    if (!u)
        return 2;
    ct_install(sema);
    rc = u->ast ? unit_process(sema, u) : 1;
    if (rc == 0) {
        for (uint32_t i = 0; i < u->items.n; i++) {
            HirDef *d = u->items.v[i];
            const CtVal *v = NULL;

            if (d && d->kind == DK_CONST)
                (void)ct_eval_const(sema, d, &v);
        }
        rc = diags_count(sema->diags, SEV_ERROR) > 0 ? 1 : 0;
    }
    if (rc == 0) {
        GenCtx *g;

        typeck_plugin.install(sema);
        generics_plugin.install(sema);
        g = gen_ctx(sema);
        /* collect requirements/implementations and install the generics stage's TcGenHooks
           before typeck types bodies (a call to a generic resolves its `where`
           clauses against the tables); the rest of the generics stage runs
           after typeck, as in cmd_check.c. */
        if (g)
            (void)gen_prepare_unit(g, genh_unit_handle(u));
        (void)sema_check_unit(sema, u);
        rc = diags_count(sema->diags, SEV_ERROR) > 0 ? 1 : 0;
        if (rc == 0 && g &&
            gen_check_unit(g, genh_unit_handle(u)) > 0)
            rc = 1;
    }
    /* Every user unit reachable from the main unit is emitted, so its HIR
       must be typed too. Importing only reads the interface; the module's
       own unit has been processed by ensure_current but not checked. */
    if (rc == 0) {
        GenCtx *g = gen_ctx(sema);
        for (uint32_t i = 0; i < sema->nmods; i++) {
            HirUnit *mu = sema->mods[i]->unit;

            if (!user_unit(mu, u))
                continue;
            if (!sema->mods[i]->loaded)
                (void)unit_process(sema, mu);
            if (g)
                (void)gen_prepare_unit(g, genh_unit_handle(mu));
            (void)sema_check_unit(sema, mu);
            if (g && diags_count(sema->diags, SEV_ERROR) == 0)
                (void)gen_check_unit(g, genh_unit_handle(mu));
        }
        rc = diags_count(sema->diags, SEV_ERROR) > 0 ? 1 : 0;
    }
    if (rc == 0)
        *out = u;
    return rc;
}

/* Emits one unit to <dir>/<name>.c. `header` is the shared header a
   multi-unit build includes; it is NULL for a single-unit build, whose output
   stays byte-identical. The writer is returned so the caller can copy its
   type and prototype sections into that header. */
static int emit_unit_c(Sema *sema, const HirUnit *u, const Options *o,
                       const char *name, const char *header, bool multi,
                       Cw *share, char **out_path, Cw **out_w) {
    const char *dir = o->build_dir && *o->build_dir ? o->build_dir : "build";
    char *file = xmalloc(strlen(name) + 3);
    char *path;
    Cw *w;
    Tc *tc;
    FILE *f;
    bool ok;

    sprintf(file, "%s.c", name);
    path = fs_join(dir, file);
    free(file);
    if (fs_mkdirs(dir) != 0) {
        fprintf(stderr, "craft: error: cannot create %s\n", dir);
        free(path);
        return 2;
    }

    tc = tc_for_sema(sema);
    w = cw_new(sema->arena, sema->map, srcmap_path(sema->map, u->file),
               !o->no_line_directives);
    if (share)
        cw_share_with(w, share);
    ctype_bind(w, tc ? tc->tctx : NULL, NULL);
    cw_set_pub_external(w, multi);
    cw_set_shared_types(w, multi);

    ok = true;
    f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "craft: error: cannot write %s\n", path);
        free(path);
        return 2;
    }
    ok = emit_unit(w, tc, u, o);
    if (ok && header)
        cw_include(w, header, false);
    cw_write(w, f);
    if (fclose(f) != 0)
        ok = false;
    if (!ok) {
        /* The emitter's reason travels on the writer because the partial C is
           deleted here; fall back to naming the file if it had none. */
        const char *why = cw_emit_err(w);

        if (why && why[0])
            fprintf(stderr, "craft: error: %s\n", why);
        else
            fprintf(stderr, "craft: error: E600-slice: cannot lower %s\n",
                    srcmap_path(sema->map, u->file));
        /* --keep-c means "leave the C behind"; keeping the partial unit on a
           failure is what makes the E600-slice comment in it readable. */
        if (!o->keep_c)
            remove(path);
        free(path);
        return 1;
    }
    if (o->verbose)
        fprintf(stderr, "craft: C: %s\n", path);
    *out_path = path;
    if (out_w)
        *out_w = w;
    return 0;
}

static int emit_c(Sema *sema, const HirUnit *u, const Options *o, char **out_path) {
    char *name = unit_name(o->files[0]);
    int rc = emit_unit_c(sema, u, o, name, NULL, false, NULL, out_path, NULL);

    free(name);
    return rc;
}

/* The C compiler: --cc wins, then the environment the build systems set
   (CRAFT_CC for this driver, CC for the usual convention), then `cc`. */
static const char *build_cc(const Options *o) {
    const char *cc = o->cc && *o->cc ? o->cc : NULL;

    if (!cc || !*cc)
        cc = getenv("CRAFT_CC");
    if (!cc || !*cc)
        cc = getenv("CC");
    return cc && *cc ? cc : "cc";
}

/* An explicit runtime directory, set by the test and CI drivers so a
   configuration links the archive built beside its own binary. */
static char *rt_lib_env(void) {
    const char *dir = getenv("CRAFT_RT_LIB");
    char *path;

    if (!dir || !*dir)
        return NULL;
    path = fs_join(dir, "libcraft.a");
    if (fs_is_regular(path))
        return path;
    free(path);
    return NULL;
}

/* The archive built by mk/runtime.mk, wherever this tree keeps it. An
   explicit --rt-lib names the directory that holds it and wins over both the
   environment and every guess derived from the toolchain root: the option was
   parsed and then ignored, so a tree whose archive lives elsewhere could not
   be built at all (D-sema). */
static char *rt_archive(const Paths *p, const char *rt_lib) {
    char *path;

    if (rt_lib && *rt_lib) {
        path = fs_join(rt_lib, "libcraft.a");
        if (fs_is_regular(path))
            return path;
        free(path);
        return NULL;
    }
    path = rt_lib_env();
    if (path)
        return path;
    if (!p)
        return NULL;
    path = fs_join(p->root, "build/libcraft.a");
    if (fs_is_regular(path))
        return path;
    free(path);
    path = paths_rt_archive(p, "craft", NULL);
    if (path)
        return path;
    if (p->rt_lib) {
        path = fs_join(p->rt_lib, "libcraft.a");
        if (fs_is_regular(path))
            return path;
        free(path);
    }
    return NULL;
}

static char *rt_include(const Paths *p) {
    char *path;

    if (!p)
        return NULL;
    path = fs_join(p->root, "runtime");
    if (fs_exists(path))
        return path;
    free(path);
    return p->rt_include ? dup_str(p->rt_include) : NULL;
}

static int run_program(const char *prog, char *const argv[]) {
    pid_t pid = fork();
    int st;

    if (pid < 0)
        return 127;
    if (pid == 0) {
        if (strchr(prog, '/'))
            execv(prog, argv);
        else {
            size_t n = strlen(prog) + 3;
            char *rel = xmalloc(n);

            snprintf(rel, n, "./%s", prog);
            execv(rel, argv);
            _exit(127);
        }
    }
    while (waitpid(pid, &st, 0) < 0)
        if (errno != EINTR)
            return 127;
    if (WIFEXITED(st))
        return WEXITSTATUS(st);
    if (WIFSIGNALED(st))
        return 128 + WTERMSIG(st);
    return 127;
}

/* ---- multi-unit build ---- */

static int unit_index(const BUnit *jobs, uint32_t n, const HirUnit *u) {
    for (uint32_t i = 0; i < n; i++)
        if (jobs[i].u == u)
            return (int)i;
    return -1;
}

/* Imported units precede their importers, so a shared header's type
   definitions and prototypes are in dependency order. */
static void topo_visit(const BUnit *jobs, uint32_t n, const HirUnit *u,
                       bool *seen, uint32_t *order, uint32_t *no) {
    int idx = unit_index(jobs, n, u);

    if (idx < 0)
        return;
    if (seen[idx])
        return;
    seen[idx] = true;
    for (uint32_t i = 0; i < u->nimports; i++) {
        const HirUnit *to = u->imports[i].mod ? u->imports[i].mod->unit : NULL;

        if (to && to != u)
            topo_visit(jobs, n, to, seen, order, no);
    }
    order[(*no)++] = (uint32_t)idx;
}

static char *obj_path(const char *cpath) {
    size_t n = strlen(cpath);
    char *p = dup_str(cpath);

    p[n - 1] = 'o';             /* .c ->.o */
    return p;
}

static void print_cc(CcRun *r, int rc) {
    if (rc == -1)
        return;
    if (r->err && r->nerr)
        fputs(r->err, stderr);
}

static void build_cc_info_free(CcInfo *cci) {
    if (!cci)
        return;
    free(cci->path);
    free(cci->name);
    free(cci->version);
    memset(cci, 0, sizeof *cci);
}

static void build_cc_common(const Options *o, const CcInfo *cci,
                            char *const *uf, size_t nuf, char **argv,
                            size_t *kp, size_t *nfp_out) {
    const char *const *fp = cc_fp_flags(cci, nfp_out);
    size_t k = *kp, i;

    argv[k++] = (char *)"-std=c99";
    /* The emitted C carries #pragma STDC FP_CONTRACT OFF; GCC warns about it
       as an unknown pragma. */
    argv[k++] = (char *)"-Wno-unknown-pragmas";
    argv[k++] = (char *)"-Wall";
    argv[k++] = (char *)"-Wextra";
    argv[k++] = (char *)"-pedantic";
    if (o && o->strict_c) {
        argv[k++] = (char *)"-Werror";
        if (cci && cci->fam == CC_CLANG) {
            argv[k++] = (char *)"-Wno-format-security";
            argv[k++] = (char *)"-Wno-unused-const-variable";
        }
    }
    for (i = 0; i < nuf; i++)
        argv[k++] = uf[i];
    for (i = 0; i < *nfp_out; i++)
        if (fp && fp[i])
            argv[k++] = (char *)fp[i];
    *kp = k;
}

static int compile_units(const Options *o, const TargetCfg *tcfg,
                         const CcInfo *cci, char *const *uf, size_t nuf,
                         BUnit *jobs, uint32_t n, const char *incdir,
                         const char *archive, const char *out, Diags *d) {
    const char *cc = build_cc(o);
    size_t nfp = 0;
    size_t base;

    (void)cc_fp_flags(cci, &nfp);
    base = 20 + nuf + 2 * o->nincdirs + nfp;
    for (uint32_t u = 0; u < n; u++) {
        size_t cap = base + 10;
        char **argv = xcalloc(cap, sizeof *argv);
        size_t k = 0, nf = 0, i;
        CcRun r;
        int rc;

        jobs[u].opath = obj_path(jobs[u].cpath);
        argv[k++] = (char *)cc;
        build_cc_common(o, cci, uf, nuf, argv, &k, &nf);
        /* Q65/Q67: the C compiler must find a cinclude'd header with the
           same -I directories the search used. */
        for (i = 0; i < (size_t)o->nincdirs; i++) {
            argv[k++] = (char *)"-I";
            argv[k++] = (char *)o->incdirs[i];
        }
        argv[k++] = (char *)"-I";
        argv[k++] = (char *)incdir;
        argv[k++] = (char *)"-c";
        argv[k++] = jobs[u].cpath;
        argv[k++] = (char *)"-o";
        argv[k++] = jobs[u].opath;
        argv[k] = NULL;

        rc = cc_run(argv, &r);
        free(argv);
        if (rc != 0) {
            const char *text = (r.err && r.nerr) ? r.err
                              : (r.out && *r.out ? r.out : "");

            if (d) {
                (void)ccerr_report(d, text,
                                   tcfg && tcfg->name && *tcfg->name
                                       ? tcfg->name : "target",
                                   NULL, 0, jobs[u].cpath);
                diags_print(d, o->json ? stdout : stderr, o->json);
            } else if (text[0]) {
                fputs(text, stderr);
            }
            free(r.out);
            free(r.err);
            if (rc == -1)
                fprintf(stderr, "craft: error: E600-slice: no C compiler found (set --cc)\n");
            remove(out);
            return 2;
        }
        print_cc(&r, rc);
        free(r.out);
        free(r.err);
    }

    {
        /* --ld-flag was parsed and then ignored, so a program calling a
           foreign function the host provides (spec/examples/print.craft's
           print_i32) could not be linked at all. */
        size_t cap = base + n + 10 + o->nld_flags;
        char **argv = xcalloc(cap, sizeof *argv);
        size_t k = 0, nf = 0, i;
        CcRun r;
        int rc;

        argv[k++] = (char *)cc;
        build_cc_common(o, cci, uf, nuf, argv, &k, &nf);
        for (i = 0; i < (size_t)o->nincdirs; i++) {
            argv[k++] = (char *)"-I";
            argv[k++] = (char *)o->incdirs[i];
        }
        argv[k++] = (char *)"-I";
        argv[k++] = (char *)incdir;
        for (uint32_t u = 0; u < n; u++)
            argv[k++] = jobs[u].opath;
        argv[k++] = (char *)archive;
        for (i = 0; i < (size_t)o->nld_flags; i++)
            argv[k++] = (char *)o->ld_flags[i];
        argv[k++] = (char *)"-o";
        argv[k++] = (char *)out;
        argv[k] = NULL;

        rc = cc_run(argv, &r);
        free(argv);
        if (rc != 0) {
            const char *text = (r.err && r.nerr) ? r.err
                              : (r.out && *r.out ? r.out : "");

            if (d && text[0]) {
                (void)ccerr_report(d, text,
                                   tcfg && tcfg->name && *tcfg->name
                                       ? tcfg->name : "target",
                                   NULL, 0, NULL);
                diags_print(d, o->json ? stdout : stderr, o->json);
            }
            if (rc == -1)
                fprintf(stderr, "craft: error: E600-slice: no C compiler found (set --cc)\n");
            free(r.out);
            free(r.err);
            remove(out);
            return 2;
        }
        print_cc(&r, rc);
        free(r.out);
        free(r.err);
        return 0;
    }
}

static int write_header(const Options *o, BUnit *jobs, uint32_t n,
                        const char *header) {
    const char *dir = o->build_dir && *o->build_dir ? o->build_dir : "build";
    char *path = fs_join(dir, header);
    bool seen[64];
    uint32_t order[64];
    uint32_t no = 0;
    FILE *f;

    if (n > 64) {
        free(path);
        return 2;
    }
    memset(seen, 0, sizeof seen);
    for (uint32_t i = 0; i < n; i++)
        topo_visit(jobs, n, jobs[i].u, seen, order, &no);

    f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "craft: error: cannot write %s\n", path);
        free(path);
        return 2;
    }
    fputs("/* Generated by craft. One header for every unit in this build. */\n"
          "#ifndef CRAFT_MULTI_UNIT_H\n"
          "#define CRAFT_MULTI_UNIT_H\n"
          "#include <stdint.h>\n"
          "#include <stddef.h>\n", f);
    for (uint32_t i = 0; i < no; i++)
        cw_write_includes(jobs[order[i]].w, f, header);
    for (uint32_t i = 0; i < no; i++)
        cw_write_fwd(jobs[order[i]].w, f);
    for (uint32_t i = 0; i < no; i++)
        cw_write_types(jobs[order[i]].w, f);
    for (uint32_t i = 0; i < no; i++)
        cw_write_protos(jobs[order[i]].w, f);
    fputs("#endif\n", f);
    if (fclose(f) != 0) {
        fprintf(stderr, "craft: error: cannot write %s\n", path);
        free(path);
        return 2;
    }
    if (o->verbose)
        fprintf(stderr, "craft: H: %s\n", path);
    free(path);
    return 0;
}

static int build_multi(Sema *sema, HirUnit *main, const Options *o,
                       const Paths *paths, const TargetCfg *tcfg) {
    char *mainname = unit_name(o->files[0]);
    char *header_file = xmalloc(strlen(mainname) + 3);
    char *archive = NULL;
    char *incdir = NULL;
    char *out = NULL;
    CcInfo cci;
    bool have_cci = false;
    char **uf = NULL;
    size_t nuf = 0;
    /* Zeroed: `opath` is only assigned by compile_units, which the
       --emit-c/--emit-only paths skip, and `done:` frees cpath/opath for
       every unit, so an uninitialised slot frees a stack pointer (D-C1). */
    BUnit jobs[64] = { 0 };
    uint32_t n = 0;
    int rc = 0;

    memset(&cci, 0, sizeof cci);
    sprintf(header_file, "%s.h", mainname);
    jobs[n].u = main;
    jobs[n].name = mainname;
    n++;
    for (uint32_t i = 0; i < sema->nmods; i++) {
        HirUnit *mu = sema->mods[i]->unit;
        char *stem;

        if (!user_unit(mu, main) || unit_index(jobs, n, mu) >= 0)
            continue;
        if (n == 64) {
            /* The unit table is a fixed 64: say so instead of dropping the
               remaining units, which used to fail much later as an undefined
               symbol in the link (D-typeck). */
            fprintf(stderr, "craft: error: build: more than 64 units, which is "
                            "the most a build supports\n");
            rc = 2;
            goto done;
        }
        stem = unit_name(srcmap_path(sema->map, mu->file));
        jobs[n].u = mu;
        jobs[n].name = unique_unit_name(jobs, n, srcmap_path(sema->map, mu->file), stem);
        free(stem);
        n++;
    }

    for (uint32_t i = 0; i < n; i++) {
        rc = emit_unit_c(sema, jobs[i].u, o, jobs[i].name, header_file, true,
                         i ? jobs[0].w : NULL, &jobs[i].cpath, &jobs[i].w);
        if (rc != 0)
            goto done;
    }
    rc = write_header(o, jobs, n, header_file);
    if (rc != 0)
        goto done;

    if (o->emit_c || o->emit_only) {
        for (uint32_t i = 0; i < n; i++)
            printf("%s\n", jobs[i].cpath);
        goto done;
    }

    (void)srcmap_add(sema->map, "<command line>", "", 0);
    if (!cc_probe(build_cc(o), &cci, sema->diags)) {
        diags_print(sema->diags, o->json ? stdout : stderr, o->json);
        rc = 2;
        goto done;
    }
    have_cci = true;
    if (!cc_options(tcfg, o, &uf, &nuf, sema->diags)) {
        diags_print(sema->diags, o->json ? stdout : stderr, o->json);
        rc = 2;
        goto done;
    }
    archive = rt_archive(paths, o->rt_lib);
    if (!archive) {
        fprintf(stderr, "craft: error: E600-slice: cannot find libcraft.a "
                        "(run make -C compiler libcraft)\n");
        rc = 2;
        goto done;
    }
    incdir = rt_include(paths);
    out = o->out && *o->out ? dup_str(o->out) : dup_str(mainname);
    rc = compile_units(o, tcfg, &cci, uf, nuf, jobs, n, incdir, archive, out,
                       sema->diags);
    if (rc == 0 && o->run) {
        char **pargv = xcalloc(o->nfiles + 1, sizeof *pargv);
        size_t m = 0;

        pargv[m++] = out;
        for (size_t i = 1; i < o->nfiles; i++)
            pargv[m++] = (char *)o->files[i];
        pargv[m] = NULL;
        rc = run_program(out, pargv);
        free(pargv);
    }

done:
    for (size_t i = 0; i < nuf; i++)
        free(uf[i]);
    free(uf);
    if (have_cci)
        build_cc_info_free(&cci);
    for (uint32_t i = 0; i < n; i++) {
        free(jobs[i].cpath);
        free(jobs[i].opath);
        if (i > 0)
            free((char *)jobs[i].name);
    }
    free(mainname);
    free(header_file);
    free(archive);
    free(incdir);
    free(out);
    return rc;
}

static const char *build_unit_label(Sema *sema, const HirUnit *u) {
    if (u && u->mod && u->mod->rel && *u->mod->rel)
        return u->mod->rel;
    if (u && sema && sema->map)
        return srcmap_path(sema->map, u->file);
    return "?";
}

/* Write the build report when --report or --report=FILE was given. The
   compiler is probed here so the report names its family, version and macro
   hash even when no explicit --cc was supplied. */
static int emit_build_report(Session *s, Sema *sema, HirUnit *main_u,
                             const TargetCfg *tcfg, const Paths *paths,
                             const Options *o) {
    const HirUnit **units = NULL;
    const char **names = NULL;
    size_t cap = 1 + (sema ? sema->nmods : 0), n = 0;
    CcInfo cci;
    bool have_cc = false;
    LinkSet set;
    ReportCtx ctx;
    int rc;

    if (!o || (!o->report && !o->report_file))
        return 0;
    if (o->json && o->report && !o->report_file) {
        fputs("craft: error: --report writes plain text to stdout and cannot "
              "be used with --json\n", stderr);
        return 2;
    }
    units = xcalloc(cap, sizeof *units);
    names = xcalloc(cap, sizeof *names);
    if (main_u) {
        units[n] = main_u;
        names[n] = build_unit_label(sema, main_u);
        n++;
    }
    if (sema) {
        for (uint32_t i = 0; i < sema->nmods; i++) {
            HirUnit *mu = sema->mods[i] ? sema->mods[i]->unit : NULL;
            bool seen = false;
            size_t j;

            if (!mu)
                continue;
            for (j = 0; j < n; j++)
                if (units[j] == mu) {
                    seen = true;
                    break;
                }
            if (seen)
                continue;
            units[n] = mu;
            names[n] = build_unit_label(sema, mu);
            n++;
        }
    }

    memset(&cci, 0, sizeof cci);
    if (cc_probe(build_cc(o), &cci, s ? s->diags : NULL)) {
        have_cc = true;
    } else {
        if (s) {
            (void)srcmap_add(s->map, "<command line>", "", 0);
            diags_print(s->diags, o->json ? stdout : stderr, o->json);
        }
        free(units);
        free(names);
        return 2;
    }
    memset(&set, 0, sizeof set);
    (void)link_set_compute(NULL, 0, "main", tcfg, &set);
    memset(&ctx, 0, sizeof ctx);
    ctx.opt = o;
    ctx.cfg = tcfg;
    ctx.cc = have_cc ? &cci : NULL;
    ctx.paths = paths;
    ctx.set = &set;
    ctx.units = (const HirUnit *const *)units;
    ctx.unit_names = (const char *const *)names;
    ctx.nunits = n;
    ctx.sema = sema;
    rc = report_emit(&ctx);
    if (have_cc) {
        free(cci.path);
        free(cci.name);
        free(cci.version);
    }
    free(units);
    free(names);
    return rc;
}

int cmd_build_legacy(Session *s) {
    const Options *o = s ? s->opt : NULL;
    SemaOpts so;
    Paths paths;
    Sema *sema;
    HirUnit *u = NULL;
    TargetCfg tcfg;
    char *cpath = NULL;
    char *out = NULL;
    char *archive = NULL;
    char *incdir = NULL;
    int rc;

    if (!o || !o->nfiles) {
        fputs("craft: error: build: no input file\n", stderr);
        return 2;
    }
    if (cmd_target_cfg(o, &tcfg) != 0)
        return 2;
    /* The C flags a build hands to the compiler are checked here, before any
       work: a build that forwarded `-ffast-math` (or `-Ofast`, which implies
       it) let the C compiler assume no NaN and no infinities, which is
       exactly what the emitted C relies on (Q172). */
    if (cmd_cc_flags_check(s, &tcfg) != 0) {
        target_free(&tcfg);
        return 2;
    }
    if (!paths_find(o->argv0, &paths)) {
        fputs("craft: error: build: cannot locate the toolchain root\n", stderr);
        target_free(&tcfg);
        return 2;
    }

    memset(&so, 0, sizeof so);
    so.json = o->json;
    so.incdirs = o->incdirs;
    so.nincdirs = (uint32_t)o->nincdirs;
    so.cc = o->cc;
    so.cflags = o->cc_flags;
    so.ncflags = (uint32_t)o->ncc_flags;
    so.defs = o->defs;
    so.ndefs = (uint32_t)o->ndefs;
    so.undefs = o->undefs;
    so.nundefs = (uint32_t)o->nundefs;
    so.std_dir = (o->std_dir && o->std_dir[0]) ? o->std_dir : paths.std_dir;
    so.out_dir = o->sci_dir;
    so.cache_root = o->cache_dir;
    so.no_cache = o->no_cache;
    so.build_dir = o->build_dir;
    so.fuel = o->fuel;
    so.ct_eval_depth = (uint32_t)o->ct_eval_depth;
    so.ct_nodes = o->ct_nodes;
    so.no_rebuild = o->no_rebuild;
    so.test_mode = o->test_mode;
    so.trace_io = o->trace_io;
    /* --embed-allow and --embed-max are the sandbox and the per-file limit
       for `embed`; the option parser accepted them and `build` did not pass
       them on, so a build compiled the same source the way a check with no
       options would (D-sema). */
    so.embed_allow = o->embed_allow;
    so.nembed_allow = (uint32_t)o->nembed_allow;
    so.embed_max = o->embed_max;
    so.tcfg = &tcfg;
    sci_m6_register();
    sema = sema_new(&so);
    (void)srcmap_add(sema->map, "<command line>", "", 0);
    (void)prelude_load(sema);
    for (LintId id = 0; id < LINT_COUNT; id++)
        if (o->lint_set[id])
            diags_set_lint(sema->diags, id, o->lint[id]);

    rc = front_end(sema, o->files[0], &u);
    diags_print(sema->diags, o->json ? stdout : stderr, o->json);
    if (rc != 0) {
        if (rc == 2)
            fprintf(stderr, "craft: error: cannot read %s\n", o->files[0]);
        sema_free(sema);
        paths_free(&paths);
        target_free(&tcfg);
        return rc == 2 ? 2 : 1;
    }

    {
        BuildPlan *plan = build_plan_new(sema, o->files[0]);

        if (!plan) {
            diags_print(sema->diags, o->json ? stdout : stderr, o->json);
            sema_free(sema);
            paths_free(&paths);
            target_free(&tcfg);
            return 1;
        }
        build_plan_free(plan);
    }
    rc = emit_build_report(s, sema, u, &tcfg, &paths, o);
    if (rc != 0) {
        sema_free(sema);
        paths_free(&paths);
        target_free(&tcfg);
        return rc;
    }

    for (uint32_t i = 0; i < sema->nmods; i++)
        if (user_unit(sema->mods[i]->unit, u)) {
            rc = build_multi(sema, u, o, &paths, &tcfg);
            sema_free(sema);
            paths_free(&paths);
            target_free(&tcfg);
            return rc;
        }

    rc = emit_c(sema, u, o, &cpath);
    sema_free(sema);
    if (rc != 0) {
        paths_free(&paths);
        target_free(&tcfg);
        return rc;
    }

    if (o->emit_c || o->emit_only) {
        printf("%s\n", cpath);
        free(cpath);
        paths_free(&paths);
        target_free(&tcfg);
        return 0;
    }

    archive = rt_archive(&paths, o->rt_lib);
    if (!archive) {
        fprintf(stderr, "craft: error: E600-slice: cannot find libcraft.a "
                        "(run make -C compiler libcraft)\n");
        free(cpath);
        paths_free(&paths);
        target_free(&tcfg);
        return 2;
    }
    incdir = rt_include(&paths);
    paths_free(&paths);

    {
        const char *cc = build_cc(o);
        char *name = unit_name(o->files[0]);
        CcInfo cci;
        bool have_cci = false;
        char **uf = NULL;
        size_t nuf = 0, nfp = 0, i;
        size_t n;
        char **argv;
        CcRun r;
        size_t k = 0, nf = 0;

        memset(&cci, 0, sizeof cci);
        memset(&r, 0, sizeof r);
        (void)cc_fp_flags(NULL, &nfp);
        out = o->out && *o->out ? dup_str(o->out) : name;
        if (out != name)
            free(name);
        (void)srcmap_add(s->map, "<command line>", "", 0);
        if (!cc_probe(cc, &cci, s->diags)) {
            diags_print(s->diags, o->json ? stdout : stderr, o->json);
            free(cpath);
            free(out);
            free(archive);
            free(incdir);
            target_free(&tcfg);
            return 2;
        }
        have_cci = true;
        if (!cc_options(&tcfg, o, &uf, &nuf, s->diags)) {
            diags_print(s->diags, o->json ? stdout : stderr, o->json);
            build_cc_info_free(&cci);
            free(cpath);
            free(out);
            free(archive);
            free(incdir);
            target_free(&tcfg);
            return 2;
        }
        (void)cc_fp_flags(&cci, &nfp);
        /* cc, -std, pragma flag, optional strict flags, user flags, fp flags,
           -I incdirs (2 per), -I incdir, cpath, archive, --ld-flag values,
           -o, out, NULL. */
        n = 20 + nuf + nfp + o->nld_flags + 2 * o->nincdirs;
        argv = xcalloc(n, sizeof *argv);
        argv[k++] = (char *)cc;
        build_cc_common(o, &cci, uf, nuf, argv, &k, &nf);
        /* Q65/Q67: the C compiler needs the same -I directories cinclude
           searched. */
        for (i = 0; i < (size_t)o->nincdirs; i++) {
            argv[k++] = (char *)"-I";
            argv[k++] = (char *)o->incdirs[i];
        }
        argv[k++] = (char *)"-I";
        argv[k++] = incdir;
        argv[k++] = cpath;
        argv[k++] = archive;
        /* --ld-flag: extra objects and libraries the program needs, e.g. the
           host function a foreign declaration names. */
        for (i = 0; i < (size_t)o->nld_flags; i++)
            argv[k++] = (char *)o->ld_flags[i];
        argv[k++] = (char *)"-o";
        argv[k++] = out;
        argv[k] = NULL;

        rc = cc_run(argv, &r);
        free(argv);
        if (rc != 0) {
            const char *text = (r.err && r.nerr) ? r.err
                              : (r.out && *r.out ? r.out : "");

            if (text[0]) {
                (void)ccerr_report(s->diags, text,
                                   tcfg.name && *tcfg.name ? tcfg.name
                                                           : "target",
                                   NULL, 0, cpath);
                diags_print(s->diags, o->json ? stdout : stderr, o->json);
            }
            if (rc == -1)
                fprintf(stderr, "craft: error: E600-slice: no C compiler found (set --cc)\n");
            remove(out);
            rc = 2;
        } else if (o->run) {
            char **pargv = xcalloc(o->nfiles + 1, sizeof *pargv);
            size_t m = 0;

            print_cc(&r, rc);
            pargv[m++] = out;
            for (i = 1; i < o->nfiles; i++)
                pargv[m++] = (char *)o->files[i];
            pargv[m] = NULL;
            rc = run_program(out, pargv);
            free(pargv);
        } else {
            print_cc(&r, rc);
        }
        free(r.out);
        free(r.err);
        for (i = 0; i < nuf; i++)
            free(uf[i]);
        free(uf);
        if (have_cci)
            build_cc_info_free(&cci);
    }
    free(cpath);
    free(out);
    free(archive);
    free(incdir);
    target_free(&tcfg);
    return rc;
}
