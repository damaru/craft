/* Running a build plan: compile each missing or stale unit through a fresh
   Session and `unit_compile`, then invoke the configured C compiler with
   `-c`. Outputs live in the --out-dir layout; a relaxed unit's FILE.c is
   compiled with cc_fp_relaxed flags and its FILE.strict.c with the strict
   flags (Q203). */

#include "build.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "base/codes.h"
#include "base/srcmap.h"
#include "driver/ccdrv.h"
#include "driver/ccerr.h"
#include "driver/ccinv.h"
#include "driver/paths.h"
#include "driver/sumry.h"
#include "driver/unit_pipe.h"
#include "session.h"
#include "sema/fsutil.h"
#include "base/strbuf.h"
#include "driver/sci_fnsum.h"
#include "sema/hir.h"



char *build_out_dir(const Options *opt) {
    const char *d = NULL;

    if (opt) {
        if (opt->out_dir && *opt->out_dir)
            d = opt->out_dir;
        else if (opt->build_dir && *opt->build_dir)
            d = opt->build_dir;
    }
    if (!d)
        d = "build";
    {
        size_t n = strlen(d) + 1;
        char *p = xmalloc(n);

        memcpy(p, d, n);
        return p;
    }
}

char *build_unit_path(const Options *opt, const char *unit_name, const char *ext) {
    char *dir = build_out_dir(opt);
    size_t dn = strlen(dir), un = unit_name ? strlen(unit_name) : 0;
    size_t en = ext ? strlen(ext) : 0;
    char *p = xmalloc(dn + 1 + un + en + 1);

    memcpy(p, dir, dn);
    p[dn] = '/';
    if (un)
        memcpy(p + dn + 1, unit_name, un);
    if (en)
        memcpy(p + dn + 1 + un, ext, en);
    p[dn + 1 + un + en] = '\0';
    free(dir);
    return p;
}

void build_artifact_free(BuildArtifact *a) {
    if (!a)
        return;
    free(a->c_path);
    free(a->strict_c_path);
    free(a->obj_path);
    free(a->strict_obj_path);
    memset(a, 0, sizeof *a);
}

static void skip_trivia(const char *s, size_t n, size_t *ip) {
    size_t i = *ip;

    for (;;) {
        while (i < n && isspace((unsigned char)s[i]))
            i++;
        if (i + 1 < n && s[i] == '/' && s[i + 1] == '/') {
            i += 2;
            while (i < n && s[i] != '\n')
                i++;
            continue;
        }
        if (i + 1 < n && s[i] == '/' && s[i + 1] == '*') {
            i += 2;
            while (i + 1 < n && !(s[i] == '*' && s[i + 1] == '/'))
                i++;
            i = i + 1 < n ? i + 2 : n;
            continue;
        }
        break;
    }
    *ip = i;
}

static bool ident_char(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

static bool take_word(const char *s, size_t n, size_t *ip, const char *word) {
    size_t i = *ip, wl = strlen(word);

    if (i + wl > n || memcmp(s + i, word, wl) != 0)
        return false;
    if (i + wl < n && ident_char(s[i + wl]))
        return false;
    *ip = i + wl;
    return true;
}

static bool take_char(const char *s, size_t n, size_t *ip, char c) {
    if (*ip >= n || s[*ip] != c)
        return false;
    (*ip)++;
    return true;
}

/* Read `pragma(fp(NAME));` items at the top of the file, the same mode
   sema records on HirUnit.fp_mode. Unknown or malformed leading syntax leaves
   the unit strict. */
static int source_fp_mode(const char *path) {
    size_t n = 0, i = 0;
    char *text;
    int mode = FPM_STRICT;

    if (!path)
        return mode;
    text = fs_read_all(path, &n);
    if (!text)
        return mode;
    skip_trivia(text, n, &i);
    while (i < n) {
        size_t save = i;
        size_t ws, we;

        if (!take_word(text, n, &i, "pragma"))
            break;
        skip_trivia(text, n, &i);
        if (!take_char(text, n, &i, '('))
            break;
        skip_trivia(text, n, &i);
        if (!take_word(text, n, &i, "fp"))
            break;
        skip_trivia(text, n, &i);
        if (!take_char(text, n, &i, '('))
            break;
        skip_trivia(text, n, &i);
        ws = i;
        while (i < n && ident_char(text[i]))
            i++;
        we = i;
        skip_trivia(text, n, &i);
        if (!take_char(text, n, &i, ')'))
            break;
        skip_trivia(text, n, &i);
        if (!take_char(text, n, &i, ')'))
            break;
        skip_trivia(text, n, &i);
        if (!take_char(text, n, &i, ';'))
            break;
        if (we - ws == 8 && memcmp(text + ws, "contract", 8) == 0)
            mode = FPM_CONTRACT;
        else if (we - ws == 7 && memcmp(text + ws, "reassoc", 7) == 0)
            mode = FPM_REASSOC;
        else if (we - ws == 6 && memcmp(text + ws, "strict", 6) == 0)
            mode = FPM_STRICT;
        else
            mode = FPM_STRICT;
        (void)save;
        skip_trivia(text, n, &i);
        break;
    }
    free(text);
    return mode;
}

static int build_run_cc_mem(const BuildRunCtx *ctx, const char *c_buf, size_t c_len,
                            const char *label, const char *obj_path, int fp_mode) {
    Diags *d = ctx ? ctx->diags : NULL;
    const Options *o = ctx ? ctx->opt : NULL;
    SrcMap *own_map = NULL;
    bool own_diags = false;
    CcInv inv;
    CcRun r;
    int rc = 0, st;

    memset(&inv, 0, sizeof inv);
    memset(&r, 0, sizeof r);
    if (!ctx || !c_buf || !obj_path)
        return 2;
    if (!d) {
        own_map = srcmap_new();
        (void)srcmap_add(own_map, "<command line>", "", 0);
        d = diags_new(own_map);
        own_diags = true;
    }
    if (!cc_inv_compile(o, ctx->cfg, ctx->cc, ctx->paths, "-", obj_path,
                        fp_mode, &inv, d)) {
        rc = 2;
        goto done;
    }
    st = cc_run_stdin(inv.argv, c_buf, c_len, &r);
    if (st == -1) {
        diag_add(d, SEV_ERROR, E_405, (Pos){ 0, 0 },
                 "cannot run C compiler '%s'",
                 inv.argc && inv.argv && inv.argv[0] ? inv.argv[0] : "cc");
        rc = 2;
    } else if (st != 0) {
        const char *text = (r.err && r.nerr) ? r.err
                          : (r.out && *r.out ? r.out : "");

        (void)ccerr_report(d, text,
                           ctx->cfg && ctx->cfg->name && *ctx->cfg->name
                               ? ctx->cfg->name : "target",
                           NULL, 0, label ? label : "<stdin>");
        rc = 2;
    }
    cc_inv_free(&inv);

done:
    free(r.out);
    free(r.err);
    if (own_diags) {
        if (diags_count(d, SEV_ERROR) > 0)
            diags_print(d, (o && o->json) ? stdout : stderr, o && o->json);
        diags_free(d);
        srcmap_free(own_map);
    }
    return rc;
}

int build_run_cc_file(const BuildRunCtx *ctx, const char *c_path,
                      const char *obj_path, int fp_mode) {
    Diags *d = ctx ? ctx->diags : NULL;
    const Options *o = ctx ? ctx->opt : NULL;
    SrcMap *own_map = NULL;
    bool own_diags = false;
    CcInv inv;
    CcRun r;
    int rc = 0, st;

    memset(&inv, 0, sizeof inv);
    memset(&r, 0, sizeof r);
    if (!ctx || !c_path || !obj_path)
        return 2;
    if (!d) {
        own_map = srcmap_new();
        (void)srcmap_add(own_map, "<command line>", "", 0);
        d = diags_new(own_map);
        own_diags = true;
    }
    if (!cc_inv_compile(o, ctx->cfg, ctx->cc, ctx->paths, c_path, obj_path,
                        fp_mode, &inv, d)) {
        rc = 2;
        goto done;
    }
    st = cc_run(inv.argv, &r);
    if (st == -1) {
        diag_add(d, SEV_ERROR, E_405, (Pos){ 0, 0 },
                 "cannot run C compiler '%s'",
                 inv.argc && inv.argv && inv.argv[0] ? inv.argv[0] : "cc");
        rc = 2;
    } else if (st != 0) {
        const char *text = (r.err && r.nerr) ? r.err
                          : (r.out && *r.out ? r.out : "");

        (void)ccerr_report(d, text,
                           ctx->cfg && ctx->cfg->name && *ctx->cfg->name
                               ? ctx->cfg->name : "target",
                           NULL, 0, c_path);
        rc = 2;
    }
    cc_inv_free(&inv);

done:
    free(r.out);
    free(r.err);
    if (own_diags) {
        if (diags_count(d, SEV_ERROR) > 0)
            diags_print(d, (o && o->json) ? stdout : stderr, o && o->json);
        diags_free(d);
        srcmap_free(own_map);
    }
    return rc;
}

static void collect_summary(const BuildRunCtx *ctx, const Summary *src) {
    BuildSummaries *c = ctx ? ctx->collect : NULL;
    Summary *dst;

    if (!c || !c->a || !src)
        return;
    if (c->n == c->cap) {
        size_t cap = c->cap ? c->cap * 2 : 8;
        const Summary **v = arena_alloc(c->a, cap * sizeof *v);

        if (c->n)
            memcpy(v, c->v, c->n * sizeof *v);
        c->v = v;
        c->cap = cap;
    }
    dst = summary_new(c->a);
    if (!dst)
        return;
    for (uint32_t i = 0; i < summary_nfn(src); i++) {
        const char *nm = summary_fn_name(src, i);
        uint32_t own, ne, e;

        if (!nm)
            continue;
        summary_fn(dst, nm);
        own = summary_fn_own(src, i);
        for (unsigned cap = 0; cap < (unsigned)CAP_COUNT; cap++)
            if (own & (1u << cap))
                summary_use(dst, (Cap)cap);
        ne = summary_fn_nedges(src, i);
        for (e = 0; e < ne; e++) {
            const char *cal = summary_fn_edge(src, i, e);

            if (cal)
                summary_call(dst, cal);
        }
    }
    c->v[c->n++] = dst;
}

int build_run_unit(const BuildRunCtx *ctx, const char *src_path,
                   const char *unit_name, BuildArtifact *out) {
    return build_run_unit_rel(ctx, src_path, unit_name, NULL, out);
}

static int summary_sidecar_write(const BuildRunCtx *ctx, const char *name,
                                 const Summary *sum) {
    char *path = build_unit_path(ctx ? ctx->opt : NULL, name, ".fnsum");
    Arena *a = arena_new();
    Sb b;
    FILE *f;
    int rc = 0;
    size_t i, n = sum ? summary_nfn(sum) : 0;

    sb_init(&b);
    sb_puts(&b, "(sci 3)\n");
    if (n > 0) {
        SciFnsumRec *recs = arena_alloc(a, n * sizeof *recs);

        memset(recs, 0, n * sizeof *recs);
        for (i = 0; i < n; i++) {
            const char *nm = summary_fn_name(sum, (uint32_t)i);
            uint32_t ne = summary_fn_nedges(sum, (uint32_t)i), e;

            recs[i].cname = nm ? nm : "";
            recs[i].bits = summary_fn_own(sum, (uint32_t)i);
            recs[i].ncallees = ne;
            if (ne) {
                const char **cs = arena_alloc(a, ne * sizeof *cs);

                for (e = 0; e < ne; e++)
                    cs[e] = summary_fn_edge(sum, (uint32_t)i, e);
                recs[i].callees = cs;
            }
        }
        sci_fnsum_write(recs, n, a, &b);
    }
    f = fopen(path, "wb");
    if (!f) {
        rc = 1;
    } else {
        if (sb_len(&b) && fwrite(sb_str(&b), 1, sb_len(&b), f) != sb_len(&b))
            rc = 1;
        if (fclose(f) != 0)
            rc = 1;
    }
    sb_free(&b);
    arena_free(a);
    free(path);
    return rc;
}

static bool summary_sidecar_read(const BuildRunCtx *ctx, const char *name,
                                 Summary **out) {
    char *path = build_unit_path(ctx ? ctx->opt : NULL, name, ".fnsum");
    bool ok = false;

    if (ctx && ctx->collect && ctx->collect->a && fs_is_regular(path)) {
        SrcMap *sm = srcmap_new();
        Diags *d;

        (void)srcmap_add(sm, "<summary>", "", 0);
        d = diags_new(sm);
        ok = summary_from_iface(NULL, ctx->collect->a, path, out, d);
        diags_free(d);
        srcmap_free(sm);
    }
    free(path);
    return ok;
}

int build_run_unit_rel(const BuildRunCtx *ctx, const char *src_path,
                       const char *unit_name, const char *unit_rel,
                       BuildArtifact *out) {
    const Options *o = ctx ? ctx->opt : NULL;
    char *out_dir;
    char *c_path = NULL, *strict_c = NULL, *obj_path = NULL, *strict_obj = NULL;
    Options uopt;
    Session *us = NULL;
    FileId root = 0;
    UnitOut *uout = NULL;
    int rc = 0, fp_mode;
    const char *name;
    char *proj_root = NULL;

    if (out)
        memset(out, 0, sizeof *out);
    if (!ctx || !o || !src_path)
        return 2;
    name = unit_name && *unit_name ? unit_name : "unit";
    out_dir = build_out_dir(o);
    if (fs_mkdirs(out_dir) != 0) {
        if (ctx->diags)
            diag_add(ctx->diags, SEV_ERROR, E_404, (Pos){ 0, 0 },
                     "cannot create output directory '%s'", out_dir);
        else
            fprintf(stderr, "craft: error: cannot create %s\n", out_dir);
        free(out_dir);
        return 2;
    }
    c_path = build_unit_path(o, name, ".c");
    strict_c = build_unit_path(o, name, ".strict.c");
    obj_path = build_unit_path(o, name, ".o");
    strict_obj = build_unit_path(o, name, ".strict.o");

    uopt = *o;
    if (o->root_dir && *o->root_dir) {
        uopt.root_dir = o->root_dir;
    } else if (o->files && o->nfiles) {
        char *real_main = fs_realpath(o->files[0]);

        if (real_main) {
            proj_root = fs_dirname(real_main);
            free(real_main);
        }
    }
    uopt.root_dir = (o->root_dir && *o->root_dir) ? o->root_dir : proj_root;
    uopt.files = &src_path;
    uopt.nfiles = 1;
    uopt.out_dir = out_dir;
    uopt.build_dir = out_dir;
    us = sess_new(&uopt);
    if (!sess_load(us, src_path, &root)) {
        rc = 2;
        goto done;
    }
    uout = xcalloc(1, sizeof *uout);
    {
        bool pipe_c = !o->keep_c && !o->emit_c && !o->emit_only &&
                      !(o->emit_lib && strcmp(o->emit_lib, "shared") == 0);

        uout->skip_c_write = pipe_c;
        fp_mode = source_fp_mode(src_path);
        rc = unit_compile_rel(us, root, name, unit_rel,
                              !(o->emit_c || o->emit_only), uout);
        if (rc == 0) {
            collect_summary(ctx, uout->summary);
            if (!o->no_cache || o->jobs > 1) {
                if (summary_sidecar_write(ctx, name, uout->summary) != 0)
                    rc = 2;
            }
        }
        if (us->diags)
            diags_print(us->diags, o->json ? stdout : stderr, o->json);
        if (rc != 0) {
            unit_out_free(uout);
            free(uout);
            uout = NULL;
            goto done;
        }
        if (o->emit_c || o->emit_only) {
            unit_out_free(uout);
            free(uout);
            uout = NULL;
            goto keep;
        }
        if (pipe_c) {
            if (!uout->c_buf) {
                if (ctx->diags)
                    diag_add(ctx->diags, SEV_ERROR, E_405, (Pos){ 0, 0 },
                             "unit_compile did not emit C for '%s'", name);
                rc = 2;
            } else {
                rc = build_run_cc_mem(ctx, uout->c_buf, uout->c_len, c_path,
                                      obj_path, fp_mode);
                if (rc == 0 && fp_mode != FPM_STRICT && uout->strict_c_buf)
                    rc = build_run_cc_mem(ctx, uout->strict_c_buf,
                                          uout->strict_c_len, strict_c,
                                          strict_obj, FPM_STRICT);
            }
            unit_out_free(uout);
            free(uout);
            uout = NULL;
            if (rc != 0)
                goto done;
            goto keep;
        }
    }
    if (uout) unit_out_free(uout);
    free(uout);
    uout = NULL;
    if (!fs_is_regular(c_path)) {
        if (ctx->diags)
            diag_add(ctx->diags, SEV_ERROR, E_405, (Pos){ 0, 0 },
                     "unit_compile did not write '%s'", c_path);
        rc = 2;
        goto done;
    }
    rc = build_run_cc_file(ctx, c_path, obj_path, fp_mode);
    if (rc == 0 && fp_mode != FPM_STRICT && fs_is_regular(strict_c))
        rc = build_run_cc_file(ctx, strict_c, strict_obj, FPM_STRICT);
    if (rc == 0 && !o->keep_c && !o->emit_c && !o->emit_only) {
        if (fs_is_regular(strict_c))
            remove(strict_c);
    }

keep:
    if (out) {
        out->c_path = c_path;
        out->strict_c_path = strict_c;
        out->obj_path = obj_path;
        out->strict_obj_path = strict_obj;
        c_path = strict_c = obj_path = strict_obj = NULL;
    }

done:
    if (us)
        sess_free(us);
    free(proj_root);
    free(c_path);
    free(strict_c);
    free(obj_path);
    free(strict_obj);
    free(out_dir);
    return rc;
}

static int build_run_plan_sequential(const BuildRunCtx *ctx, const BuildPlan *plan) {
    size_t i, n;

    n = build_plan_count(plan);
    for (i = 0; i < n; i++) {
        int state = build_plan_state(plan, i);
        const char *name = build_plan_name(plan, i);
        bool need = state == BUILD_UNIT_REBUILD;
        int rc;

        if (build_plan_skip(plan, i))
            continue;
        if (state == BUILD_UNIT_UNREBUILDABLE)
            return 1;
        if (ctx->opt && (ctx->opt->emit_c || ctx->opt->emit_only))
            need = true;
        if (!need && state == BUILD_UNIT_CURRENT) {
            char *op = build_unit_path(ctx->opt, name, ".o");

            if (!fs_is_regular(op))
                need = true;
            free(op);
        }
        if (!need && state == BUILD_UNIT_CURRENT &&
            ctx->collect && ctx->collect->a) {
            Summary *sum = NULL;

            if (summary_sidecar_read(ctx, name, &sum) && sum)
                collect_summary(ctx, sum);
            else
                need = true;
        }
        if (!need)
            continue;
        if (!build_plan_has_source(plan, i))
            return 2;
        {
            const char *src = build_plan_source(plan, i);

            if (!src)
                return 2;
            rc = build_run_unit_rel(ctx, src, name, build_plan_rel(plan, i), NULL);
        }
        if (rc != 0)
            return rc;
    }
    return 0;
}

#ifndef _WIN32
static bool plan_task_ready(const BuildPlan *plan, const unsigned char *done, size_t i) {
    size_t k, nd = build_plan_ndeps(plan, i);

    for (k = 0; k < nd; k++) {
        long d = build_plan_dep(plan, i, k);

        if (d >= 0 && (size_t)d < build_plan_count(plan) && !done[(size_t)d])
            return false;
    }
    return true;
}

static int build_run_plan_parallel(const BuildRunCtx *ctx, const BuildPlan *plan, int jobs) {
    size_t i, n = build_plan_count(plan);
    unsigned char *done = xcalloc(n ? n : 1, 1);
    unsigned char *running = xcalloc(n ? n : 1, 1);
    pid_t *pids = xcalloc(n ? n : 1, sizeof *pids);
    const char **names = xcalloc(n ? n : 1, sizeof *names);
    size_t pending = 0, active = 0;
    int fail = 0;

    for (i = 0; i < n; i++) {
        int state = build_plan_state(plan, i);
        const char *name = build_plan_name(plan, i);
        bool need = state == BUILD_UNIT_REBUILD;

        if (build_plan_skip(plan, i)) {
            done[i] = 1;
            continue;
        }
        if (state == BUILD_UNIT_UNREBUILDABLE) {
            fail = 1;
            goto out;
        }
        if (ctx->opt && (ctx->opt->emit_c || ctx->opt->emit_only))
            need = true;
        if (!need && state == BUILD_UNIT_CURRENT) {
            char *op = build_unit_path(ctx->opt, name, ".o");

            if (!fs_is_regular(op))
                need = true;
            free(op);
        }
        if (!need && state == BUILD_UNIT_CURRENT &&
            ctx->collect && ctx->collect->a) {
            Summary *sum = NULL;

            if (summary_sidecar_read(ctx, name, &sum) && sum)
                collect_summary(ctx, sum);
            else
                need = true;
        }
        if (!need) {
            done[i] = 1;
            continue;
        }
        if (!build_plan_has_source(plan, i) || !build_plan_source(plan, i)) {
            fail = 2;
            goto out;
        }
        names[i] = name;
        pending++;
    }

    while (active > 0 || (!fail && pending > 0)) {
        while (!fail && active < (size_t)jobs && pending > 0) {
            size_t pick = n;
            pid_t pid;

            for (i = 0; i < n; i++) {
                if (!done[i] && !running[i] && names[i] &&
                    plan_task_ready(plan, done, i)) {
                    pick = i;
                    break;
                }
            }
            if (pick == n)
                break;
            fflush(NULL);
            pid = fork();
            if (pid < 0) {
                fail = 2;
                break;
            }
            if (pid == 0) {
                int rc = build_run_unit_rel(ctx, build_plan_source(plan, pick),
                                            names[pick], build_plan_rel(plan, pick),
                                            NULL);

                fflush(NULL);
                _exit(rc);
            }
            running[pick] = 1;
            pids[pick] = pid;
            active++;
            pending--;
        }
        if (active == 0) {
            if (!fail && pending > 0)
                fail = 2;
            break;
        }
        {
            int st = 0;
            pid_t got = waitpid(-1, &st, 0);

            if (got < 0) {
                if (errno == EINTR)
                    continue;
                fail = 2;
                break;
            }
            for (i = 0; i < n; i++)
                if (running[i] && pids[i] == got)
                    break;
            if (i >= n)
                continue;
            running[i] = 0;
            done[i] = 1;
            active--;
            {
                int rc = WIFEXITED(st) ? WEXITSTATUS(st) : 2;

                if (rc != 0) {
                    if (!fail)
                        fail = rc;
                } else if (ctx->collect && ctx->collect->a) {
                    Summary *sum = NULL;

                    if (summary_sidecar_read(ctx, names[i], &sum) && sum)
                        collect_summary(ctx, sum);
                }
            }
        }
    }

out:
    fs_cache_clear();
    free(done);
    free(running);
    free(pids);
    free(names);
    return fail;
}
#endif

int build_run_plan(const BuildRunCtx *ctx, const BuildPlan *plan) {
    int jobs;

    if (!ctx || !plan)
        return 2;
    jobs = (ctx->opt && ctx->opt->jobs > 1) ? ctx->opt->jobs : 1;
#ifndef _WIN32
    if (jobs > 1)
        return build_run_plan_parallel(ctx, plan, jobs);
#endif
    (void)jobs;
    return build_run_plan_sequential(ctx, plan);
}
