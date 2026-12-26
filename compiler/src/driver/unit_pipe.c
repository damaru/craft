#define _POSIX_C_SOURCE 200809L

#include "unit_pipe.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/codes.h"
#include "base/srcmap.h"
#include "caps/caps.h"
#include "check/check.h"
#include "conc/conc.h"
#include "dyn/dyn.h"
#include "cmds.h"
#include "ct/ct.h"
#include "ct/embed.h"
#include "ct/value.h"
#include "driver/ccdrv.h"
#include "driver/ccerr.h"
#include "driver/ccinv.h"
#include "driver/options.h"
#include "driver/paths.h"
#include "driver/sci_fnsum.h"
#include "driver/sumry.h"
#include "driver/target.h"
#include "inject.h"
#include "lower/cwriter.h"
#include "lower/emit.h"
#include "lower/emit_int.h"
#include "lower/lower.h"
#include "proof/proof.h"
#include "proof/sci_laws.h"
#include "sema/fsutil.h"
#include "sema/gen_hir.h"
#include "sema/generics.h"
#include "sema/interface.h"
#include "sema/prelude.h"
#include "sema/resolve.h"
#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/tcfg.h"
#include "sema/typeck.h"
#include "sir/sir.h"

/* The lowering entry point is defined by the lowering stage's lower_api.c. When that file
   and the dispatch file are present in the source tree the reference is
   an ordinary strong one, so the linker pulls the archive member in; while
   this driver slice is built alone (before those code-2 files land) a weak
   reference keeps the build linkable and the check-only path still runs. */
#if defined(__has_include)
# if __has_include("lower/lower_api.c") && __has_include("lower/emit_c.c")
#  define SC_HAVE_LOWER_API 1
# endif
#endif
#ifndef SC_HAVE_LOWER_API
# if defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) extern int lower_unit(const LowerOpts *o, const SirUnit *u,
                                            Arena *a, Diags *d, LowerOut *out);
# endif
#endif

#define UP_MAX_HOOKS 16
static UnitPipeFn up_hooks[2][UP_MAX_HOOKS];
static size_t up_nhooks[2];

void unit_pipe_hook(UnitPipePoint at, UnitPipeFn fn) {
    int idx;

    if (!fn || (at != UP_AFTER_CHECKS && at != UP_AFTER_LOWER))
        return;
    idx = (int)at;
    if (up_nhooks[idx] >= UP_MAX_HOOKS)
        return;
    up_hooks[idx][up_nhooks[idx]++] = fn;
}

static int run_hooks(UnitPipePoint at, Session *s, const SirUnit *u,
                     const LowerOut *lo) {
    size_t i;
    int idx = (int)at;

    for (i = 0; i < up_nhooks[idx]; i++) {
        int rc = up_hooks[idx][i](s, u, lo);

        if (rc != 0)
            return rc;
    }
    return 0;
}

static bool have_errors(const Diags *d) {
    return d && diags_count(d, SEV_ERROR) > 0;
}

/* The full check_unit pass needs the SirUnit kept for lowering. */
static int unit_pipe_check_sir(Session *s, Sema *sema, HirUnit *u,
                               CheckCx **out_cx, SirUnit *su) {
    const Options *o = s ? s->opt : NULL;
    GenCtx *g;
    CheckCx *cx;
    Tc *tc;

    typeck_plugin.install(sema);
    generics_plugin.install(sema);
    conc_plugin.install(sema);
    dyn_plugin.install(sema);
    g = gen_ctx(sema);
    cx = arena_alloc(sema->arena, sizeof *cx);
    memset(cx, 0, sizeof *cx);
    cx->s = s;
    cx->sema = sema;
    cx->gen = g;
    tc = tc_for_sema(sema);
    cx->tc = tc ? tc->tctx : NULL;
    cx->diags = sema->diags;
    cx->opt.skip_unsafe = true;
    if (o) {
        cx->opt.dump_sir = o->dump_sir;
        cx->opt.explain_drops = o->explain_drops;
        cx->opt.dump_facts = o->dump_facts;
    }
    check_register_gen_hooks(cx);
    if (g)
        (void)gen_prepare_unit(g, genh_unit_handle(u));
    (void)sema_check_unit(sema, u);
    if (have_errors(sema->diags))
        return 1;
    if (stage_generics_unit(sema, u, o ? o->dump_reqs : false,
                            o ? o->dump_insts : false) > 0)
        return 1;
    if (have_errors(sema->diags))
        return 1;
    {
        Diags *real = cx->diags;
        Diags *sink = diags_new(sema->map);

        cx->diags = sink ? sink : real;
        (void)check_unit(cx, u, su);
        cx->diags = real;
        if (sink)
            diags_free(sink);
    }
    if (have_errors(sema->diags))
        return 1;
    *out_cx = cx;
    return 0;
}

static char *unit_stem(Arena *a, const char *path) {
    const char *base = path ? strrchr(path, '/') : NULL;
    const char *dot;
    size_t n;

    base = base ? base + 1 : (path ? path : "unit");
    dot = strrchr(base, '.');
    n = (dot && dot != base) ? (size_t)(dot - base) : strlen(base);
    return arena_strndup(a, base, n);
}

static bool want_c_output(const Options *o) {
    if (!o)
        return false;
    if (o->emit_c || o->emit_only)
        return true;
    if (o->out_dir && *o->out_dir)
        return true;
    if (o->build_dir && *o->build_dir)
        return true;
    if (o->cmd && strcmp(o->cmd, "build") == 0)
        return true;
    return false;
}

static const char *c_out_dir(const Options *o) {
    if (o) {
        if (o->out_dir && *o->out_dir)
            return o->out_dir;
        if (o->build_dir && *o->build_dir)
            return o->build_dir;
    }
    return "sc-out";
}

static int write_cw(Session *s, Cw *w, const char *path) {
    FILE *f;

    if (!w || !path)
        return 2;
    f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "craft: error: cannot write %s\n", path);
        return 2;
    }
    cw_write(w, f);
    if (fclose(f) != 0) {
        fprintf(stderr, "craft: error: cannot write %s\n", path);
        return 2;
    }
    if (s && s->opt && s->opt->verbose)
        fprintf(stderr, "craft: C: %s\n", path);
    return 0;
}

static const char *cc_program_name(const Options *o) {
    const char *cc = o && o->cc && *o->cc ? o->cc : NULL;

    if (!cc)
        cc = getenv("CRAFT_CC");
    if (!cc || !*cc)
        cc = getenv("CC");
    return cc && *cc ? cc : "cc";
}

static int check_one_c(Session *s, const TargetCfg *cfg, const Cw *w,
                       const char *c_path, int fp_mode,
                       CcInfo *probed, bool *have_probed) {
    const Options *o = s ? s->opt : NULL;
    Sema *sema = NULL;
    const CcInfo *cci = NULL;
    Paths paths;
    CcInv inv;
    CcRun r;
    const LayoutChk *checks = NULL;
    size_t nchecks = 0, clen;
    char *obj;
    int rc = 0, st;

    if (!o || !c_path)
        return 2;
    if (s && s->map)
        (void)srcmap_add(s->map, "<command line>", "", 0);
    if (!paths_find(o->argv0, &paths)) {
        fprintf(stderr, "craft: error: --strict-c: cannot locate the toolchain root\n");
        return 2;
    }
    if (have_probed && *have_probed)
        cci = probed;
    else {
        const char *cc = cc_program_name(o);

        memset(probed, 0, sizeof *probed);
        if (!cc_probe(cc, probed, s ? s->diags : NULL)) {
            if (s) {
                (void)srcmap_add(s->map, "<command line>", "", 0);
                diags_print(s->diags, o->json ? stdout : stderr, o->json);
            }
            paths_free(&paths);
            return 2;
        }
        *have_probed = true;
        cci = probed;
    }
    clen = strlen(c_path);
    obj = xmalloc(clen + 8);
    memcpy(obj, c_path, clen);
    memcpy(obj + clen, ".chk.o", 7);
    memset(&inv, 0, sizeof inv);
    memset(&r, 0, sizeof r);
    if (!cc_inv_compile(o, cfg, cci, &paths, c_path, obj, fp_mode, &inv,
                        s ? s->diags : NULL)) {
        if (s)
            diags_print(s->diags, o->json ? stdout : stderr, o->json);
        free(obj);
        paths_free(&paths);
        return 2;
    }
    st = cc_run(inv.argv, &r);
    if (st == -1) {
        fprintf(stderr, "craft: error: cannot run C compiler '%s'\n",
                inv.argv && inv.argc ? inv.argv[0] : "cc");
        rc = 2;
    } else if (st != 0) {
        const char *text = (r.err && r.nerr) ? r.err
                          : (r.out && *r.out ? r.out : "");

        if (w)
            checks = cw_checks(w, &nchecks);
        if (s)
            (void)ccerr_report(s->diags, text, "target", checks, nchecks, c_path);
        else
            fputs(text, stderr);
        rc = 2;
    }
    remove(obj);
    free(obj);
    free(r.out);
    free(r.err);
    cc_inv_free(&inv);
    paths_free(&paths);
    (void)sema;
    return rc;
}

static bool unit_proof_discharged(void *cx, uint32_t call_id) {
    return proof_discharged((const ProofResult *)cx, call_id);
}

static const char *sci_law_status_str(Status st) {
    switch (st) {
    case ST_PROVED: return "proved";
    case ST_PROVED_PRELUDE: return "proved-prelude";
    case ST_PROVED_ASSUMING: return "proved-assuming";
    case ST_TESTED: return "tested";
    case ST_ASSUMED: return "assumed";
    case ST_AXIOM: return "axiom";
    case ST_CHECKED_BY: return "checked";
    case ST_RUNTIME: return "runtime";
    case ST_OPEN: return "open";
    case ST_FAILED: return "failed";
    }
    return "assumed";
}

static void unit_record_sci_laws(Sema *sema, HirUnit *u, const Options *o,
                                 const ProofResult *pr, const char *prelude_hash) {
    SciLawsData d;
    uint32_t i, j;

    if (!sema || !u)
        return;
    memset(&d, 0, sizeof d);
    if (prelude_hash && prelude_hash[0])
        d.prelude_sha256 = prelude_hash;
    else if (pr && pr->prelude_sha256[0])
        d.prelude_sha256 = pr->prelude_sha256;
    if (o && o->require && o->require[0])
        d.gate = o->require;
    if (pr && pr->nobls > 0 && pr->obls) {
        d.laws = arena_alloc(sema->arena, pr->nobls * sizeof *d.laws);
        d.nlaws = pr->nobls;
        for (i = 0; i < pr->nobls; i++) {
            const Obl *ob = &pr->obls[i];
            const char *nm = ob->name ? intern_str(sema->in, ob->name, NULL) : "";

            d.laws[i].name = nm ? nm : "";
            d.laws[i].status = sci_law_status_str(ob->st);
            d.laws[i].nassumes = ob->deps.n;
            if (ob->deps.n > 0 && ob->deps.v) {
                const char **av = arena_alloc(sema->arena,
                                              ob->deps.n * sizeof *av);
                for (j = 0; j < ob->deps.n; j++) {
                    const char *an = ob->deps.v[j].name
                        ? intern_str(sema->in, ob->deps.v[j].name, NULL)
                        : "";
                    av[j] = an ? an : "";
                }
                d.laws[i].assumes = av;
            } else {
                d.laws[i].assumes = NULL;
            }
        }
    }
    sci_laws_reset(sema, u);
    (void)sci_laws_set(sema, u, &d);
}

static bool unit_wants_proof(const Options *o, const HirUnit *u) {
    uint32_t i;

    /* Toolchain library units are not part of the user's proved program:
       C.5 policy and --require gates apply to the units of the program under
       proof, not to unrelated stdlib declarations. */
    if (u && (u->provided || (u->mod && u->mod->in_std)))
        return false;
    if (o && (o->require || o->judge || o->proof_report || o->emit_core_set ||
              o->dump_core))
        return true;
    if (!u)
        return false;
    for (i = 0; i < u->items.n; i++) {
        const HirDef *d = u->items.v[i];

        if (!d)
            continue;
        if (d->kind == DK_LAW)
            return true;
        if ((d->kind == DK_FN || d->kind == DK_METHOD) &&
            d->ast && d->ast->kind == NK_FN && d->ast->list2.n > 0)
            return true;
    }
    return false;
}

int unit_pipe_lower_named(Session *s, Sema *sema, HirUnit *u,
                          const char *unit_name, UnitOut *out) {
    const Options *o = s ? s->opt : NULL;
    CheckCx *cx = NULL;
    SirUnit su;
    LowerOpts lo;
    LowerOut lo_out;
    Arena *a;
    ProofCx pcx;
    bool have_pcx = false;
    ProofResult *pr = NULL;
    int rc;

    if (out) {
        bool skip_c_write = out->skip_c_write;

        memset(out, 0, sizeof *out);
        out->skip_c_write = skip_c_write;
    }
    if (!s || !sema || !u || !out || !o)
        return 2;
    if (have_errors(sema->diags))
        return 1;
    memset(&su, 0, sizeof su);
    rc = unit_pipe_check_sir(s, sema, u, &cx, &su);
    if (rc != 0)
        return 1;
    rc = run_hooks(UP_AFTER_CHECKS, s, &su, NULL);
    if (rc != 0)
        return rc;
    if (have_errors(sema->diags))
        return 1;

    {
        char prelude_hash[65];

        (void)prelude_sha256(sema, prelude_hash);
        if (unit_wants_proof(o, u)) {
            ProofOpts po;
            ProofTarget pt;

            proof_opts_from(&po, o);
            proof_target_from(&pt, sema->opts.tcfg);
            proof_cx_init(&pcx, sema->arena, sema->in, sema->diags, &po, pt);
            pcx.sema = sema;
            have_pcx = true;
            pr = proof_run_unit(&pcx, u, &su);
            if (pr)
                unit_record_sci_laws(sema, u, o, pr, prelude_hash);
            if (have_errors(sema->diags)) {
                proof_cx_free(&pcx);
                return 1;
            }
            if (pr && o->require && gate_exit(pr, po.require) != 0) {
                diag_add(sema->diags, SEV_ERROR, E_514, (Pos){0, 0},
                         "proof obligations do not meet --require=%s", o->require);
                proof_cx_free(&pcx);
                return 1;
            }
        } else {
            /* Every unit records the prelude/laws hash, even when it states no
               law or contract of its own: the link check requires all units
               of a program to agree on it. */
            unit_record_sci_laws(sema, u, o, NULL, prelude_hash);
        }
    }

    memset(&lo, 0, sizeof lo);
    lo.cfg = sema->opts.tcfg;
    lo.cc = sema->opts.cc_info ? (const CcInfo *)sema->opts.cc_info : NULL;
    lo.line_directives = !o->no_line_directives;
    lo.test_mode = o->test_mode;
    lo.bounds_checks = !o->f_disable_boundscheck;
    lo.restrict_off = o->restrict_mode && strcmp(o->restrict_mode, "off") == 0;
    {
        const char *dp = srcmap_path(sema->map, u->file);
        const char *slash = dp ? strrchr(dp, '/') : NULL;

        lo.display_path = slash ? slash + 1 : (dp ? dp : "");
    }
    lo.discharged = pr ? unit_proof_discharged : NULL;
    lo.discharged_cx = pr;
    lo.gen = gen_ctx(sema);
    lo.chk = cx;
    a = s->arena ? s->arena : sema->arena;
    memset(&lo_out, 0, sizeof lo_out);

#ifndef SC_HAVE_LOWER_API
    if (!lower_unit) {
        /* lower_api.c is not in this compiler slice yet: every check above
           ran, and the C write waits for the merged lowering entry point. */
        out->lowered = false;
        out->fp_mode = u->fp_mode;
        if (have_pcx)
            proof_cx_free(&pcx);
        return 0;
    }
#endif
    summary_set_leaf_fn(capmap_leaf);
    rc = lower_unit(&lo, &su, a, sema->diags, &lo_out);
    if (have_pcx)
        proof_cx_free(&pcx);
    if (rc != 0) {
        if (have_errors(sema->diags))
            return 1;
        {
            const char *why = lo_out.cw ? cw_emit_err(lo_out.cw) : "";

            if (why && why[0])
                fprintf(stderr, "craft: error: %s\n", why);
            else
                fprintf(stderr, "craft: error: E600-slice: cannot lower %s\n",
                        lo.display_path ? lo.display_path : "<input>");
        }
        return 1;
    }
    out->cw = lo_out.cw;
    out->strict_cw = lo_out.strict_cw;
    out->summary = lo_out.sum;
    out->exports = lo_out.exports;
    out->nexports = lo_out.nexports;
    out->fp_mode = u->fp_mode;
    out->lowered = true;

    if (o->check_target && out->summary && sema->opts.tcfg) {
        CapSet avail = caps_selected(sema->opts.tcfg);
        CapClose *cc = caps_close(out->summary, NULL, 0, sema->arena);
        uint32_t fi, nf = summary_nfn(out->summary);

        for (fi = 0; fi < nf; fi++) {
            const char *fn = summary_fn_name(out->summary, fi);
            CapSet need = caps_closed(cc, fn);
            CapSet miss = need & ~avail;

            if (miss != 0)
                capmsg_e214(sema->diags, (Pos){ u->file, 0 }, fn ? fn : "?",
                            miss, sema->opts.tcfg);
        }
        if (have_errors(sema->diags))
            return 1;
    }

    rc = run_hooks(UP_AFTER_LOWER, s, &su, &lo_out);
    if (rc != 0)
        return rc;
    if (have_errors(sema->diags))
        return 1;
    if (!want_c_output(o))
        return 0;
    if (out && out->skip_c_write) {
        FILE *mf;

        mf = open_memstream(&out->c_buf, &out->c_len);
        if (!mf)
            return 2;
        cw_write(lo_out.cw, mf);
        if (fclose(mf) != 0)
            return 2;
        if (lo_out.strict_cw) {
            mf = open_memstream(&out->strict_c_buf, &out->strict_c_len);
            if (!mf)
                return 2;
            cw_write(lo_out.strict_cw, mf);
            if (fclose(mf) != 0)
                return 2;
        }
        return 0;
    }
    {
        const char *dir = c_out_dir(o);
        char *stem = (unit_name && *unit_name)
                         ? arena_strndup(s->arena, unit_name, strlen(unit_name))
                         : unit_stem(s->arena, srcmap_path(sema->map, u->file));
        char *file = xmalloc(strlen(stem) + 3);
        char *path;
        char *spath = NULL;
        int wr;

        sprintf(file, "%s.c", stem);
        if (fs_mkdirs(dir) != 0) {
            fprintf(stderr, "craft: error: cannot create %s\n", dir);
            free(file);
            return 2;
        }
        path = fs_join(dir, file);
        wr = write_cw(s, lo_out.cw, path);
        if (wr == 0 && lo_out.strict_cw) {
            char *sfile = xmalloc(strlen(stem) + 10);

            sprintf(sfile, "%s.strict.c", stem);
            spath = fs_join(dir, sfile);
            free(sfile);
            wr = write_cw(s, lo_out.strict_cw, spath);
        }
        if (wr == 0) {
            out->c_path = arena_strndup(s->arena, path, strlen(path));
            if (spath)
                out->strict_c_path = arena_strndup(s->arena, spath,
                                                   strlen(spath));
        }
        if (wr == 0 && o->strict_c) {
            CcInfo probed;
            bool have_probed = false;

            if (out->c_path)
                wr = check_one_c(s, sema->opts.tcfg, lo_out.cw, out->c_path,
                                 u->fp_mode, &probed, &have_probed);
            if (wr == 0 && out->strict_c_path)
                wr = check_one_c(s, sema->opts.tcfg, lo_out.strict_cw,
                                 out->strict_c_path, FPM_STRICT,
                                 &probed, &have_probed);
            if (have_probed) {
                free(probed.path);
                free(probed.name);
                free(probed.version);
            }
        }
        free(path);
        free(spath);
        free(file);
        if (wr != 0)
            return wr;
    }
    return 0;
}

int unit_pipe_lower(Session *s, Sema *sema, HirUnit *u, UnitOut *out) {
    return unit_pipe_lower_named(s, sema, u, NULL, out);
}

static int apply_injects_local(Sema *sema, const Options *o, HirUnit *u) {
    Inject *inj;
    size_t i;

    if (!o->ninject)
        return 0;
    inj = xcalloc(o->ninject, sizeof *inj);
    for (i = 0; i < o->ninject; i++) {
        char err[256];

        if (!inject_parse(o->inject[i], &inj[i], err, sizeof err)) {
            fprintf(stderr, "craft: error: %s\n", err);
            for (size_t k = 0; k < i; k++)
                inject_free(&inj[k]);
            free(inj);
            return 2;
        }
    }
    for (i = 0; i < o->ninject; i++) {
        size_t len = 0;

        (void)srcmap_text(sema->map, u->file, &len);
        if (inj[i].off > len) {
            fprintf(stderr,
                    "craft: error: --inject-diag offset %u is past the end of %s\n",
                    (unsigned)inj[i].off, o->files[0]);
            for (size_t k = 0; k < o->ninject; k++)
                inject_free(&inj[k]);
            free(inj);
            return 2;
        }
        inject_apply(sema->diags, u->file, &inj[i]);
    }
    for (i = 0; i < o->ninject; i++)
        inject_free(&inj[i]);
    free(inj);
    return 0;
}

int iface_write_atomic(Sema *s, const HirUnit *u, const char *path);

static char *up_strdup(const char *s) {
    size_t n = s ? strlen(s) + 1u : 1u;
    char *p = xmalloc(n);
    if (s) memcpy(p, s, n);
    else p[0] = '\0';
    return p;
}

void unit_out_free(UnitOut *out) {
    size_t i;
    CExport *ex;
    if (!out) return;
    free(out->c_buf);
    out->c_buf = NULL;
    out->c_len = 0;
    free(out->strict_c_buf);
    out->strict_c_buf = NULL;
    out->strict_c_len = 0;
    if (!out->exports) return;
    ex = (CExport *)out->exports;
    for (i = 0; i < out->nexports; i++) {
        free((void *)ex[i].name);
        free((void *)ex[i].src_name);
        free((void *)ex[i].file);
    }
    free(ex);
    out->exports = NULL;
    out->nexports = 0;
}


int unit_compile(Session *s, FileId root, UnitOut *out) {
    return unit_compile_with(s, root, NULL, false, out);
}

int unit_compile_with(Session *s, FileId root, const char *unit_name,
                      bool write_iface, UnitOut *out) {
    return unit_compile_rel(s, root, unit_name, NULL, write_iface, out);
}

int unit_compile_rel(Session *s, FileId root, const char *unit_name,
                     const char *unit_rel, bool write_iface, UnitOut *out) {
    const Options *o = s ? s->opt : NULL;
    SemaOpts so;
    Paths paths;
    TargetCfg tcfg;
    CcInfo cci;
    bool have_cc = false;
    Sema *sema = NULL;
    HirUnit *u = NULL;
    char *root_alloc = NULL;
    const char *project_root = NULL;
    int rc;

    (void)root;
    if (out) {
        bool skip_c_write = out->skip_c_write;

        memset(out, 0, sizeof *out);
        out->skip_c_write = skip_c_write;
    }
    if (!s || !o || !o->nfiles)
        return 2;
    if (cmd_target_cfg(o, &tcfg) != 0)
        return 2;
    if (cmd_cc_flags_check(s, &tcfg) != 0) {
        target_free(&tcfg);
        return 2;
    }
    memset(&cci, 0, sizeof cci);
    if (o->cc) {
        if (!cc_probe(o->cc, &cci, s->diags)) {
            (void)srcmap_add(s->map, "<command line>", "", 0);
            diags_print(s->diags, o->json ? stdout : stderr, o->json);
            target_free(&tcfg);
            return 2;
        }
        have_cc = true;
    }
    (void)paths_find(o->argv0, &paths);
    so = (SemaOpts){ 0 };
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
    if (o->root_dir && *o->root_dir) {
        project_root = o->root_dir;
    } else if (o->files && o->nfiles) {
        char *real_main = fs_realpath(o->files[0]);

        if (real_main) {
            root_alloc = fs_dirname(real_main);
            free(real_main);
            project_root = root_alloc;
        }
    }
    so.root_dir = project_root;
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
    so.embed_allow = o->embed_allow;
    so.nembed_allow = (uint32_t)o->nembed_allow;
    so.embed_max = o->embed_max;
    so.tcfg = &tcfg;
    if (have_cc)
        so.cc_info = (const struct CcInfo *)(const void *)&cci;
    sci_m6_register();
    sema = sema_new(&so);
    (void)prelude_load(sema);
    for (LintId id = 0; id < LINT_COUNT; id++)
        if (o->lint_set[id])
            diags_set_lint(sema->diags, id, o->lint[id]);
    u = sema_load_main(sema, o->files[0]);
    if (!u) {
        diags_print(sema->diags, o->json ? stdout : stderr, o->json);
        fprintf(stderr, "craft: error: cannot read %s\n", o->files[0]);
        sema_free(sema);
        paths_free(&paths);
        free(root_alloc);
        if (have_cc) {
            free(cci.path);
            free(cci.name);
            free(cci.version);
        }
        target_free(&tcfg);
        return 2;
    }
    u->test_mode = o->test_mode;
    if (unit_rel && *unit_rel && u && u->mod)
        u->mod->rel = arena_strndup(sema->arena, unit_rel, strlen(unit_rel));
    rc = apply_injects_local(sema, o, u);
    if (rc == 0) {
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
    }
    if (rc == 0)
        rc = unit_pipe_lower_named(s, sema, u, unit_name, out);
    if (rc == 0 && write_iface && u->mod &&
        !(u->mod->provided || u->mod->in_std)) {
        char *ip = iface_path_for(sema, u->mod);

        if (out && out->summary) {
            uint32_t fi, nf = summary_nfn(out->summary);

            sci_fnsum_reset(sema, u);
            for (fi = 0; fi < nf; fi++) {
                uint32_t ei, ne = summary_fn_nedges(out->summary, fi);
                const char **callees = NULL;
                SciFnsumRec rec;

                if (ne) {
                    callees = arena_alloc(sema->arena, ne * sizeof *callees);
                    for (ei = 0; ei < ne; ei++)
                        callees[ei] = summary_fn_edge(out->summary, fi, ei);
                }
                rec.cname = summary_fn_name(out->summary, fi);
                rec.bits = summary_fn_own(out->summary, fi);
                rec.callees = callees;
                rec.ncallees = ne;
                (void)sci_fnsum_add(sema, u, &rec);
            }
        }
        if (!ip)
            rc = 2;
        else if (iface_write_atomic(sema, u, ip) != 0) {
            fprintf(stderr, "craft: error: cannot write %s\n", ip);
            rc = 2;
        }
        free(ip);
    }
    if (diags_count(sema->diags, SEV_ERROR) > 0 || rc == 0)
        diags_print(sema->diags, o->json ? stdout : stderr, o->json);
    if (rc == 0 && out && out->exports && out->nexports > 0) {
        CExport *cp = xcalloc(out->nexports, sizeof *cp);
        size_t ei;
        for (ei = 0; ei < out->nexports; ei++) {
            cp[ei] = out->exports[ei];
            cp[ei].name = up_strdup(out->exports[ei].name);
            cp[ei].src_name = out->exports[ei].src_name
                            ? up_strdup(out->exports[ei].src_name) : NULL;
            cp[ei].file = out->exports[ei].file
                        ? up_strdup(out->exports[ei].file) : NULL;
            cp[ei].ty = NULL; /* Type lives in Sema; callers use names/flags. */
        }
        out->exports = cp;
    } else if (out && rc != 0) {
        out->exports = NULL;
        out->nexports = 0;
    }
    sema_free(sema);
    paths_free(&paths);
    free(root_alloc);
    if (have_cc) {
        free(cci.path);
        free(cci.name);
        free(cci.version);
    }
    target_free(&tcfg);
    return rc == 0 ? 0 : (rc == 2 ? 2 : 1);
}
