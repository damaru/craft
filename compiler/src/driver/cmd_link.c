#include "cmd_sema.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/codes.h"
#include "base/diag.h"
#include "base/strbuf.h"
#include "ccdrv.h"
#include "ccerr.h"
#include "ccinv.h"
#include "cmds.h"
#include "driver/build.h"
#include "driver/link.h"
#include "driver/paths.h"
#include "driver/sci_fnsum.h"
#include "driver/sumry.h"
#include "driver/target.h"
#include "ldmsg.h"
#include "options.h"
#include "paths.h"
#include "sema/fsutil.h"
#include "sema/hir.h"
#include "sema/interface.h"
#include "sema/prelude.h"
#include "sema/sci_doc.h"
#include "sema/sexp.h"
#include "sema/sema.h"
#include "sema/tcfg.h"
#include "session.h"
#include "target.h"

typedef struct Inputs {
    const char **v;
    size_t n, cap;
} Inputs;

typedef struct OwnedPaths {
    char **v;
    size_t n, cap;
} OwnedPaths;

static void inputs_add(Inputs *in, const char *s) {
    if (!s)
        return;
    if (in->n + 2 > in->cap) {
        in->cap = in->cap ? in->cap * 2 : 16;
        in->v = xrealloc(in->v, in->cap * sizeof *in->v);
    }
    in->v[in->n++] = s;
    in->v[in->n] = NULL;
}

static void owned_add(OwnedPaths *o, char *s) {
    if (!s)
        return;
    if (o->n == o->cap) {
        o->cap = o->cap ? o->cap * 2 : 8;
        o->v = xrealloc(o->v, o->cap * sizeof *o->v);
    }
    o->v[o->n++] = s;
}

static void owned_free(OwnedPaths *o) {
    size_t i;

    for (i = 0; i < o->n; i++)
        free(o->v[i]);
    free(o->v);
    o->v = NULL;
    o->n = o->cap = 0;
}

static char *link_out_dir(const Options *o) {
    const char *d = NULL;

    if (o) {
        if (o->out_dir && *o->out_dir)
            d = o->out_dir;
        else if (o->build_dir && *o->build_dir)
            d = o->build_dir;
    }
    if (!d)
        d = "sc-out";
    {
        size_t n = strlen(d) + 1;
        char *p = xmalloc(n);

        memcpy(p, d, n);
        return p;
    }
}

static char *link_unit_path(const Options *o, const char *name, const char *ext) {
    char *dir = link_out_dir(o);
    size_t dn = strlen(dir), un = name ? strlen(name) : 0;
    size_t en = ext ? strlen(ext) : 0;
    char *p = xmalloc(dn + 1 + un + en + 1);

    memcpy(p, dir, dn);
    p[dn] = '/';
    if (un)
        memcpy(p + dn + 1, name, un);
    if (en)
        memcpy(p + dn + 1 + un, ext, en);
    p[dn + 1 + un + en] = '\0';
    free(dir);
    return p;
}

static const char *target_label(const TargetCfg *cfg) {
    return cfg && cfg->name && *cfg->name ? cfg->name : "host";
}

static bool ends_with(const char *s, const char *suf) {
    size_t a, b;

    if (!s || !suf)
        return false;
    a = strlen(s);
    b = strlen(suf);
    return a >= b && strcmp(s + a - b, suf) == 0;
}

/* Parse the `@fnsum` section of one interface file into S.  A missing
   interface or a unit with no summary yields an empty summary; malformed
   section data is a link error. */
static bool summary_from_iface(Sema *sema, Arena *a, const char *path,
                               Summary **out, Diags *d) {
    Summary *sum = summary_new(a);
    char *text;
    size_t len = 0;
    SexpDoc *doc;
    SexpNode *root;
    const SexpSection *sec;

    (void)sema;
    *out = sum;
    if (!sum)
        return false;
    if (!path || !fs_is_regular(path))
        return true;
    text = fs_read_all(path, &len);
    if (!text)
        return true;
    doc = sexp_doc_new();
    root = sexp_read(doc, d, 0, text, len);
    if (!root) {
        sexp_doc_free(doc);
        free(text);
        return false;
    }
    sec = sexp_section_find(doc, "fnsum");
    if (sec && sec->form) {
        SciFnsumRec *recs = NULL;
        size_t nr = 0, i;

        if (!sci_fnsum_parse(sec->form, a, &recs, &nr)) {
            diag_add(d, SEV_ERROR, E_406, (Pos){ 0, 0 },
                     "malformed @fnsum section in '%s'", path);
            sexp_doc_free(doc);
            free(text);
            return false;
        }
        for (i = 0; i < nr; i++) {
            uint32_t c;

            summary_fn(sum, recs[i].cname);
            for (c = 0; c < (uint32_t)CAP_COUNT; c++)
                if (recs[i].bits & (1u << c))
                    summary_use(sum, (Cap)c);
            for (c = 0; c < recs[i].ncallees; c++)
                summary_call(sum, recs[i].callees[c]);
        }
    }
    sexp_doc_free(doc);
    free(text);
    return true;
}

static int compile_c_to_obj(Sema *sema, const Options *o, const TargetCfg *cfg,
                            const CcInfo *cci, const Paths *paths,
                            const char *cfile, const char *obj) {
    CcInv inv;
    CcRun r;
    int rc;

    memset(&inv, 0, sizeof inv);
    memset(&r, 0, sizeof r);
    if (!cc_inv_compile(o, cfg, cci, paths, cfile, obj, FPM_STRICT, &inv,
                        sema->diags)) {
        diags_print(sema->diags, o->json ? stdout : stderr, o->json);
        return 2;
    }
    rc = cc_run(inv.argv, &r);
    cc_inv_free(&inv);
    if (rc == -1) {
        free(r.out);
        free(r.err);
        fputs("safec: error: link: no C compiler found\n", stderr);
        return 2;
    }
    if (rc != 0) {
        const char *text = (r.err && r.nerr) ? r.err
                          : (r.out && *r.out ? r.out : "");

        (void)ccerr_report(sema->diags, text,
                           cfg && cfg->name && *cfg->name ? cfg->name
                                                           : "target",
                           NULL, 0, cfile);
        diags_print(sema->diags, o->json ? stdout : stderr, o->json);
        free(r.out);
        free(r.err);
        return 2;
    }
    free(r.out);
    free(r.err);
    return 0;
}

static void add_archive_if_present(Inputs *in, OwnedPaths *owned,
                                   const Paths *paths, const char *group,
                                   const char *name) {
    char *p = paths_rt_archive(paths, group, name);

    if (p) {
        inputs_add(in, p);
        owned_add(owned, p);
    }
}

int cmd_link(Session *s) {
    const Options *o = s ? s->opt : NULL;
    TargetCfg tcfg;
    CcInfo cci;
    Paths paths;
    SemaOpts so;
    Sema *sema = NULL;
    BuildPlan *plan = NULL;
    Arena *sarena = NULL;
    const Summary **sums = NULL;
    size_t nsums = 0;
    Inputs in;
    OwnedPaths owned;
    LinkSet set;
    char *out = NULL;
    char *out_dir = NULL;
    char *init_c = NULL;
    CcInv inv;
    CcRun run;
    int rc = 0, st;
    char *target = NULL;
    bool have_cc = false;
    Options lopt;
    const char **extra_inc = NULL;
    char *rt_root = NULL;
    const char **sci_paths = NULL;
    size_t nsci = 0, capsci = 0;
    size_t capsums = 128;

    if (!o || !o->nfiles) {
        fputs("safec: error: link: no input file\n", stderr);
        return 2;
    }
    if (cmd_target_cfg(o, &tcfg) != 0)
        return 2;
    if (cmd_cc_flags_check(s, &tcfg) != 0) {
        target_free(&tcfg);
        return 2;
    }
    if (!paths_find(o->argv0, &paths)) {
        fputs("safec: error: link: cannot locate the toolchain root\n", stderr);
        target_free(&tcfg);
        return 2;
    }
    memset(&cci, 0, sizeof cci);
    {
        const char *cc = o->cc && *o->cc ? o->cc : getenv("CC");

        if (!cc || !*cc)
            cc = "cc";
        if (!cc_probe(cc, &cci, s->diags)) {
            (void)srcmap_add(s->map, "<command line>", "", 0);
            diags_print(s->diags, o->json ? stdout : stderr, o->json);
            paths_free(&paths);
            target_free(&tcfg);
            return 2;
        }
        have_cc = true;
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
    so.fuel = o->fuel;
    so.ct_eval_depth = (uint32_t)o->ct_eval_depth;
    so.ct_nodes = o->ct_nodes;
    so.no_rebuild = o->no_rebuild;
    so.test_mode = o->test_mode;
    so.trace_io = o->trace_io;
    so.embed_allow = o->embed_allow;
    so.nembed_allow = (uint32_t)o->nembed_allow;
    so.embed_max = o->embed_max;
    so.tcfg = &tcfg;
    if (have_cc)
        so.cc_info = (const struct CcInfo *)(const void *)&cci;
    sema = sema_new(&so);
    (void)srcmap_add(sema->map, "<command line>", "", 0);
    (void)prelude_load(sema);
    sci_m6_register();

    lopt = *o;
    rt_root = paths.root ? fs_join(paths.root, "runtime") : NULL;
    if (rt_root && fs_exists(rt_root)) {
        extra_inc = xmalloc((o->nincdirs + 1) * sizeof *extra_inc);
        for (size_t i = 0; i < o->nincdirs; i++)
            extra_inc[i] = o->incdirs[i];
        extra_inc[o->nincdirs] = rt_root;
        lopt.incdirs = extra_inc;
        lopt.nincdirs = o->nincdirs + 1;
    }

    memset(&in, 0, sizeof in);
    memset(&owned, 0, sizeof owned);
    memset(&set, 0, sizeof set);
    sarena = arena_new();
    sums = xcalloc(capsums, sizeof *sums);

    /* A `.sc` main gives a build plan; compiled units may also be named
       directly as objects, C files, or interfaces. */
    for (size_t i = 0; i < o->nfiles; i++) {
        const char *f = o->files[i];

        if (!f)
            continue;
        if (ends_with(f, ".sc")) {
            size_t n, k;

            if (plan)
                build_plan_free(plan);
            plan = build_plan_new(sema, f);
            if (!plan) {
                diags_print(sema->diags, o->json ? stdout : stderr, o->json);
                rc = 1;
                goto done;
            }
            n = build_plan_count(plan);
            for (k = 0; k < n; k++) {
                const char *name = build_plan_name(plan, k);
                const char *iface = build_plan_iface(plan, k);
                char *obj = link_unit_path(o, name, ".o");
                char *cfile = link_unit_path(o, name, ".c");
                Summary *sum = NULL;

                if (!summary_from_iface(sema, sarena, iface, &sum,
                                        sema->diags)) {
                    diags_print(sema->diags, o->json ? stdout : stderr,
                                o->json);
                    free(obj);
                    free(cfile);
                    rc = 2;
                    goto done;
                }
                if (nsums == capsums) {
                    capsums *= 2;
                    sums = xrealloc(sums, capsums * sizeof *sums);
                }
                sums[nsums++] = sum;
                if (!fs_is_regular(obj)) {
                    if (fs_is_regular(cfile)) {
                        rc = compile_c_to_obj(sema, &lopt, &tcfg, &cci, &paths,
                                              cfile, obj);
                        if (rc != 0) {
                            free(obj);
                            free(cfile);
                            goto done;
                        }
                    } else {
                        diag_add(sema->diags, SEV_ERROR, E_406, (Pos){ 0, 0 },
                                 "link: missing compiled object '%s' for unit '%s'",
                                 obj, name ? name : "?");
                        diags_print(sema->diags, o->json ? stdout : stderr,
                                    o->json);
                        free(obj);
                        free(cfile);
                        rc = 1;
                        goto done;
                    }
                }
                inputs_add(&in, obj);
                owned_add(&owned, obj);
                {
                    char *sobj = link_unit_path(o, name, ".strict.o");

                    if (fs_is_regular(sobj)) {
                        inputs_add(&in, sobj);
                        owned_add(&owned, sobj);
                    } else {
                        free(sobj);
                    }
                }
                free(cfile);
            }
        } else if (ends_with(f, ".sci")) {
            Summary *sum = NULL;

            if (nsci == capsci) {
                capsci = capsci ? capsci * 2 : 8;
                sci_paths = xrealloc(sci_paths, capsci * sizeof *sci_paths);
            }
            sci_paths[nsci++] = f;
            if (!summary_from_iface(sema, sarena, f, &sum, sema->diags)) {
                diags_print(sema->diags, o->json ? stdout : stderr, o->json);
                rc = 2;
                goto done;
            }
            if (nsums == capsums) {
                capsums *= 2;
                sums = xrealloc(sums, capsums * sizeof *sums);
            }
            sums[nsums++] = sum;
            {
                size_t n = strlen(f);
                char *obj;

                if (n >= 4 && strcmp(f + n - 4, ".sci") == 0) {
                    obj = xmalloc(n);
                    memcpy(obj, f, n - 4);
                    memcpy(obj + n - 4, ".o", 3);
                    obj[n - 1] = '\0';
                } else {
                    obj = xmalloc(n + 3);
                    memcpy(obj, f, n);
                    memcpy(obj + n, ".o", 3);
                }
                if (fs_is_regular(obj)) {
                    inputs_add(&in, obj);
                    owned_add(&owned, obj);
                } else {
                    free(obj);
                }
            }
        } else {
            inputs_add(&in, f);
        }
    }

    (void)link_set_compute_objects((const Summary *const *)sums, nsums, "main", &tcfg, &set);

    {
        BuildPlan *check_tmp = NULL;
        const BuildPlan *check_plan = plan;

        if (!check_plan && nsci > 0) {
            check_tmp = build_plan_from_ifaces(sci_paths, nsci);
            check_plan = check_tmp;
        }
        if (check_plan) {
            LinkCtx lc;

            memset(&lc, 0, sizeof lc);
            lc.plan = check_plan;
            lc.cfg = &tcfg;
            lc.set = &set;
            lc.d = sema->diags;
            rc = link_checks_run(&lc);
            if (rc != 0) {
                diags_print(sema->diags, o->json ? stdout : stderr, o->json);
                if (check_tmp)
                    build_plan_free(check_tmp);
                goto done;
            }
        }
        if (check_tmp)
            build_plan_free(check_tmp);
    }

    out_dir = link_out_dir(o);
    if (fs_mkdirs(out_dir) != 0) {
        fprintf(stderr, "safec: error: link: cannot create %s\n", out_dir);
        rc = 2;
        goto done;
    }
    if (o->out && *o->out) {
        out = xmalloc(strlen(o->out) + 1);
        strcpy(out, o->out);
    } else if (plan && build_plan_count(plan) > 0) {
        const char *nm = build_plan_name(plan, build_plan_count(plan) - 1);

        out = xmalloc(strlen(nm ? nm : "a.out") + 1);
        strcpy(out, nm ? nm : "a.out");
    } else {
        out = xmalloc(6);
        strcpy(out, "a.out");
    }

    init_c = link_unit_path(o, "sc_program_init", ".c");
    {
        char *src = link_init_source(&set);
        FILE *f = fopen(init_c, "wb");

        if (!f) {
            free(src);
            fprintf(stderr, "safec: error: cannot write %s\n", init_c);
            rc = 2;
            goto done;
        }
        fputs(src, f);
        free(src);
        if (fclose(f) != 0) {
            fprintf(stderr, "safec: error: cannot write %s\n", init_c);
            rc = 2;
            goto done;
        }
        inputs_add(&in, init_c);
    }
    if (set.thread)
        add_archive_if_present(&in, &owned, &paths, "thread",
                               set.thread_name ? set.thread_name : "single");
    if (set.gc) {
        const char *gn = tcfg.binding_path[0] && *tcfg.binding_path[0]
                             ? tcfg.binding_path[0] : "boehm";
        const char *slash = strrchr(gn, '/');

        add_archive_if_present(&in, &owned, &paths, "gc",
                               slash ? slash + 1 : gn);
    }
    if (set.os && set.os_name)
        add_archive_if_present(&in, &owned, &paths, "os", set.os_name);
    if (set.thread)
        add_archive_if_present(&in, &owned, &paths, "thread",
                               set.thread_name ? set.thread_name : "single");
    if (set.math)
        add_archive_if_present(&in, &owned, &paths, "math", "core-math");
    add_archive_if_present(&in, &owned, &paths, "trap", NULL);
    if (tcfg.hosted)
        add_archive_if_present(&in, &owned, &paths, "platform", NULL);
    if (!tcfg.c_mem)
        add_archive_if_present(&in, &owned, &paths, "mem", NULL);

    memset(&inv, 0, sizeof inv);
    memset(&run, 0, sizeof run);
    if (!cc_inv_link(&lopt, &tcfg, &cci, &paths, (const char *const *)in.v, in.n, out, &inv,
                     sema->diags)) {
        diags_print(s->diags, o->json ? stdout : stderr, o->json);
        rc = 2;
        goto done;
    }
    st = cc_run(inv.argv, &run);
    cc_inv_free(&inv);
    if (st == -1) {
        fputs("safec: error: link: cannot run the C compiler\n", stderr);
        free(run.out);
        free(run.err);
        rc = 2;
        goto done;
    }
    if (st != 0) {
        Sb b;

        sb_init(&b);
        if (run.err && *run.err)
            sb_puts(&b, run.err);
        if (run.out && *run.out) {
            if (sb_len(&b))
                sb_putc(&b, '\n');
            sb_puts(&b, run.out);
        }
        size_t tl = strlen(target_label(&tcfg));
        target = xmalloc(tl + 1);
        memcpy(target, target_label(&tcfg), tl + 1);
        (void)ldmsg_report(sema->diags, sb_str(&b), target);
        diags_print(sema->diags, o->json ? stdout : stderr, o->json);
        sb_free(&b);
        free(run.out);
        free(run.err);
        remove(out);
        rc = 2;
        goto done;
    }
    free(run.out);
    free(run.err);

done:
    if (init_c && !(o && (o->keep_c || o->emit_c)))
        remove(init_c);
    free(sci_paths);
    free(extra_inc);
    free(rt_root);
    free(init_c);
    free(out);
    free(out_dir);
    free(target);
    owned_free(&owned);
    free(in.v);
    free(sums);
    if (sarena)
        arena_free(sarena);
    if (plan)
        build_plan_free(plan);
    if (sema)
        sema_free(sema);
    if (have_cc) {
        free(cci.path);
        free(cci.name);
        free(cci.version);
    }
    paths_free(&paths);
    target_free(&tcfg);
    return rc;
}
