#include "cmd_sema.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "ct/ct.h"
#include "ct/value.h"
#include "diag.h"
#include "driver/ccdrv.h"
#include "driver/paths.h"
#include "driver/target.h"
#include "cmds.h"
#include "lower/ctype.h"
#include "lower/cwriter.h"
#include "lower/emit.h"
#include "options.h"
#include "sema/fsutil.h"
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

static void paths_free(Paths *p) {
    free(p->root);
    free(p->target_dir);
    free(p->std_dir);
    free(p->prelude_dir);
    free(p->rt_include);
    free(p->rt_lib);
    memset(p, 0, sizeof *p);
}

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
        typeck_plugin.install(sema);
        (void)sema_check_unit(sema, u);
        rc = diags_count(sema->diags, SEV_ERROR) > 0 ? 1 : 0;
    }
    if (rc == 0)
        *out = u;
    return rc;
}

static int emit_c(Sema *sema, const HirUnit *u, const Options *o, char **out_path) {
    const char *dir = o->build_dir && *o->build_dir ? o->build_dir : "build";
    char *name = unit_name(o->files[0]);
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
        fprintf(stderr, "safec: error: cannot create %s\n", dir);
        free(name);
        free(path);
        return 2;
    }
    free(name);

    tc = tc_for_sema(sema);
    w = cw_new(sema->arena, sema->map, srcmap_path(sema->map, u->file),
               !o->no_line_directives);
    ctype_bind(w, tc ? tc->tctx : NULL, NULL);

    f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "safec: error: cannot write %s\n", path);
        free(path);
        return 2;
    }
    ok = emit_unit(w, tc, u, o);
    cw_write(w, f);
    if (fclose(f) != 0)
        ok = false;
    if (!ok) {
        fprintf(stderr, "safec: error: E600-slice: cannot lower %s\n",
                srcmap_path(sema->map, u->file));
        remove(path);
        free(path);
        return 1;
    }
    if (o->verbose)
        fprintf(stderr, "safec: C: %s\n", path);
    *out_path = path;
    return 0;
}

/* The archive built by mk/runtime.mk, wherever this tree keeps it. */
static char *rt_archive(const Paths *p) {
    char *path;

    if (!p)
        return NULL;
    path = fs_join(p->root, "build/libsafec.a");
    if (fs_is_regular(path))
        return path;
    free(path);
    path = paths_rt_archive(p, "safec", NULL);
    if (path)
        return path;
    if (p->rt_lib) {
        path = fs_join(p->rt_lib, "libsafec.a");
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
        }
        _exit(127);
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

int cmd_build(Session *s) {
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
        fputs("safec: error: build: no input file\n", stderr);
        return 2;
    }
    if (!paths_find(NULL, &paths)) {
        fputs("safec: error: build: cannot locate the toolchain root\n", stderr);
        return 2;
    }

    memset(&so, 0, sizeof so);
    so.json = o->json;
    so.incdirs = o->incdirs;
    so.nincdirs = (uint32_t)o->nincdirs;
    so.std_dir = o->std_dir;
    so.out_dir = o->sci_dir;
    so.fuel = o->fuel;
    so.no_rebuild = o->no_rebuild;
    so.test_mode = o->test_mode;
    so.trace_io = o->trace_io;
    tcfg_host(&tcfg);
    tcfg.debug = !o->release;
    tcfg.test_mode = o->test_mode;
    if (o->ptr_bits)
        (void)tcfg_set(&tcfg, "ptr-bits", o->ptr_bits);
    so.tcfg = &tcfg;
    sema = sema_new(&so);
    (void)prelude_load(sema);
    for (LintId id = 0; id < LINT_COUNT; id++)
        if (o->lint_set[id])
            diags_set_lint(sema->diags, id, o->lint[id]);

    rc = front_end(sema, o->files[0], &u);
    diags_print(sema->diags, o->json ? stdout : stderr, o->json);
    if (rc != 0) {
        if (rc == 2)
            fprintf(stderr, "safec: error: cannot read %s\n", o->files[0]);
        sema_free(sema);
        paths_free(&paths);
        return rc == 2 ? 2 : 1;
    }

    rc = emit_c(sema, u, o, &cpath);
    sema_free(sema);
    if (rc != 0) {
        paths_free(&paths);
        return rc;
    }

    if (o->emit_c || o->emit_only) {
        printf("%s\n", cpath);
        free(cpath);
        paths_free(&paths);
        return 0;
    }

    archive = rt_archive(&paths);
    if (!archive) {
        fprintf(stderr, "safec: error: E600-slice: cannot find libsafec.a "
                        "(run make -C compiler libsafec)\n");
        free(cpath);
        paths_free(&paths);
        return 2;
    }
    incdir = rt_include(&paths);
    paths_free(&paths);

    {
        const char *cc = o->cc && *o->cc ? o->cc : "cc";
        char *name = unit_name(o->files[0]);
        /* cc, -std, -Wall, -Wextra, -Wpedantic, -Wno-unknown-pragmas, -I, incdir,
           cpath, archive, -o, out, NULL */
        size_t n = 14 + o->ncc_flags;
        char **argv = xcalloc(n, sizeof *argv);
        CcRun r;
        size_t k = 0;

        out = o->out && *o->out ? dup_str(o->out) : name;
        if (out != name)
            free(name);
        argv[k++] = (char *)cc;
        argv[k++] = "-std=c11";
        argv[k++] = "-Wall";
        argv[k++] = "-Wextra";
        argv[k++] = "-Wpedantic";
        /* We emit `#pragma STDC FP_CONTRACT OFF` for every unit; gcc does not
           implement it, so silence the unknown-pragma warning it produces. */
        argv[k++] = "-Wno-unknown-pragmas";
        for (size_t i = 0; i < o->ncc_flags; i++)
            argv[k++] = (char *)o->cc_flags[i];
        argv[k++] = "-I";
        argv[k++] = incdir;
        argv[k++] = cpath;
        argv[k++] = archive;
        argv[k++] = "-o";
        argv[k++] = out;
        argv[k] = NULL;

        rc = cc_run(argv, &r);
        free(argv);
        if (r.err && r.nerr)
            fputs(r.err, stderr);
        if (r.out && *r.out)
            fputs(r.out, stdout);
        free(r.out);
        free(r.err);
        if (rc == -1) {
            fprintf(stderr, "safec: error: E600-slice: no C compiler found (set --cc)\n");
            rc = 2;
        } else if (rc == 0 && o->run) {
            char **pargv = xcalloc(o->nfiles + 1, sizeof *pargv);
            size_t m = 0;

            pargv[m++] = out;
            for (size_t i = 1; i < o->nfiles; i++)
                pargv[m++] = (char *)o->files[i];
            pargv[m] = NULL;
            rc = run_program(out, pargv);
            free(pargv);
        }
    }
    free(cpath);
    free(out);
    free(archive);
    free(incdir);
    return rc;
}
