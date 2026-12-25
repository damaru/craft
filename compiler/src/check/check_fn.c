/* borrowck checker driver (borrowck; compiler/docs/sir.md "Position in the
 * pipeline", spec/borrow-checker.md §10).
 *
 * One function body is one `check_fn` call: build the SIR (`sir_build_fn`),
 * verify it, then run the passes in the fixed order of the design:
 *
 *   verify
 *   diverge_run
 *   moves_run -> OwnInfo
 *   elab_run static drops at joins; renumbers
 *   verify
 *   registered passes at CP_AFTER_ELAB
 *   regions_run -> RegionCx, LoanFlow
 *   conflict_run
 *   registered passes at CP_AFTER_CONFLICT
 *   unsafe_run
 *   sendsync_run
 *   gcroots_run
 *   registered passes at CP_AFTER_UNSAFE
 *   facts_build -> BodyFacts
 *   dump_sir / explain_drops / facts_dump
 *
 * The pass table is fixed and registered passes are appended explicitly with
 * `check_register_pass` (decision D9: registration, not weak symbols; none
 * are registered by borrowck). The checker's own pass entry points live in their
 * own files; until a later stage lands, the `stub_*.c` files define them as
 * no-ops returning 0.
 *
 * Closure bodies are children of their parent body (`SirBody.closures`).
 * They are verified and checked recursively with the parent's loans visible
 * through the upvar types; `sir_dump` and `explain_drops` print the whole
 * tree of one top-level body (the fact dump is per `BodyFacts`).
 *
 * Build errors stop the body; ownership and borrow errors do not stop the
 * later passes (a body can report E001 and E002 together).
 *
 * `sir_build_body` lowers one body without the borrow passes (build, verify,
 * moves, elab) with diagnostics suppressed, for the lowering stage's imported generic
 * bodies.
 *
 * `borrowck_plugin` is the `SemaPlugin` installed by cmd_check.c at session
 * init: it creates the session's `CheckCx` state and calls
 * `check_register_gen_hooks` (the generics Send/Sync hook). `stage_check` is the
 * `borrowck` row of the driver's Stage table and the entry cmd_check uses
 * after the generics stage: it attaches the session and the dump options to
 * the installed `CheckCx` and runs `check_unit`. In the parse-only stage
 * pipeline (no Sema/plugin installed) it is a no-op. */

#include <stdlib.h>
#include <string.h>

#include "check.h"

#include "base/codes.h"
#include "driver/options.h"
#include "sema/generics.h"
#include "sema/hir.h"
#include "sema/iface_inline.h"
#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/tcfg.h"
#include "sir/intrin.h"
#include "sir/sirbuild.h"
#include "vec.h"

/* ---- diagnostics helpers ---- */

static size_t err_count(const CheckCx *cx) {
    return cx && cx->diags ? diags_count(cx->diags, SEV_ERROR) : 0;
}

/* The spelling of SEMA's symbol S. Names on HIR declarations live in the
 * Sema interner; fall back to the process-wide lookup for bodies built by a
 * test harness. */
static const char *sym_name(const CheckCx *cx, Sym s) {
    const Interner *in = NULL;
    const char *p;

    if (!s)
        return "?";
    if (cx && cx->sema)
        in = cx->sema->in;
    else if (cx && cx->s)
        in = cx->s->in;
    p = in ? intern_str(in, s, NULL) : NULL;
    if (!p || !p[0])
        p = intern_str_any(s);
    return p && p[0] ? p : "?";
}

static void internal_verify_error(CheckCx *cx, const SirBody *b, const char *phase) {
    if (!cx || !cx->diags)
        return;
    diag_add(cx->diags, SEV_ERROR, E_399, b ? b->pos : (Pos){ 0, 0 },
             "internal error: SIR of function `%s` failed verification %s",
             sym_name(cx, b ? b->name : 0), phase);
}

static void internal_build_error(CheckCx *cx, const struct HirDef *fn) {
    if (!cx || !cx->diags)
        return;
    diag_add(cx->diags, SEV_ERROR, E_399, fn ? fn->pos : (Pos){ 0, 0 },
             "internal error: cannot build SIR for function `%s`",
             sym_name(cx, fn ? fn->name : 0));
}

/* ---- registered passes (explicit registration) ---- */

typedef struct RegPass {
    char *name;
    CheckPassFn fn;
    CheckPhase phase;
} RegPass;

static RegPass *reg_passes;
static size_t nreg_passes;
static size_t capreg_passes;

static char *name_copy(const char *s) {
    size_t n;
    char *p;

    if (!s)
        s = "";
    n = strlen(s);
    p = (char *)xmalloc(n + 1);
    memcpy(p, s, n + 1);
    return p;
}

void check_register_pass(const char *name, CheckPassFn fn, CheckPhase phase) {
    size_t i;

    if (!fn)
        return;
    /* Re-registering a name replaces it in place (keeping the earlier
     * position), so a session initialisation that runs twice does not run a
     * pass twice. */
    for (i = 0; i < nreg_passes; i++) {
        if (strcmp(reg_passes[i].name, name ? name : "") == 0) {
            free(reg_passes[i].name);
            reg_passes[i].name = name_copy(name);
            reg_passes[i].fn = fn;
            reg_passes[i].phase = phase;
            return;
        }
    }
    if (nreg_passes == capreg_passes) {
        size_t cap = capreg_passes ? capreg_passes * 2 : 8;

        reg_passes = (RegPass *)xrealloc(reg_passes, cap * sizeof *reg_passes);
        capreg_passes = cap;
    }
    reg_passes[nreg_passes].name = name_copy(name);
    reg_passes[nreg_passes].fn = fn;
    reg_passes[nreg_passes].phase = phase;
    nreg_passes++;
}

/* Run every registered pass of phase PH in registration order. */
static int run_registered(CheckCx *cx, SirBody *b, CheckPhase ph) {
    size_t i, n = nreg_passes;
    int errs = 0;

    for (i = 0; i < n; i++) {
        size_t before, after;
        int r;

        if (reg_passes[i].phase != ph || !reg_passes[i].fn)
            continue;
        before = err_count(cx);
        r = reg_passes[i].fn(cx, b);
        after = err_count(cx);
        if (r < 0)
            r = -r;
        errs += r > 0 ? r : (int)(after > before ? after - before : 0);
    }
    return errs;
}

/* ---- per-body side-table allocation ---- */

static OwnInfo own_alloc(const SirBody *b) {
    OwnInfo own;
    size_t n;

    own.entry = NULL;
    own.move_site = NULL;
    if (!b || !b->nblocks || !b->nlocals)
        return own;
    n = (size_t)b->nblocks * (size_t)b->nlocals;
    own.entry = (OwnState *)base_calloc_n(n, sizeof *own.entry, "check own state");
    own.move_site = (SirPt *)base_calloc_n(n, sizeof *own.move_site, "check own move site");
    return own;
}

static void own_free(OwnInfo *own) {
    if (!own)
        return;
    free(own->entry);
    free(own->move_site);
    own->entry = NULL;
    own->move_site = NULL;
}

/* Run one pass and fold both its return value (error count) and any
 * SEV_ERROR diagnostics it added directly into ERRS. */
#define CHECK_PASS(cx, errs, expr) do { \
    size_t _cb_before = err_count(cx); \
    int _cb_r = (expr); \
    size_t _cb_after = err_count(cx); \
    if (_cb_r < 0) \
        _cb_r = -_cb_r; \
    (errs) += _cb_r > 0 ? _cb_r \
                        : (int)(_cb_after > _cb_before ? _cb_after - _cb_before : 0); \
} while (0)

/* ---- the fixed pass order of one body ---- */

/* Verify, run the passes in the design order, build the facts and run the
 * dumps for BODY and its closure children. Returns the error count; sets
 * *FATAL when the SIR is structurally invalid (build/elaboration break the
 * SIR invariant) so the caller must not expose the body. */
static int process_body(CheckCx *cx, SirBody *b, BodyFacts **out_facts,
                        bool top, bool *fatal) {
    OwnInfo own;
    RegionCx rcx;
    LoanFlow lf;
    BodyFacts *facts = NULL;
    int errs = 0;
    uint32_t i;

    if (out_facts)
        *out_facts = NULL;
    if (!cx || !b) {
        if (fatal)
            *fatal = true;
        return 1;
    }

    /* Raw body: numbering is idempotent (the builder already numbered it) and
     * makes a hand-built body verifiable too. */
    (void)sir_number(b);
    if (sir_verify(b, NULL) != 0) {
        internal_verify_error(cx, b, "after the builder");
        if (fatal)
            *fatal = true;
        return 1;
    }

    CHECK_PASS(cx, errs, diverge_run(cx, b));

    own = own_alloc(b);
    CHECK_PASS(cx, errs, moves_run(cx, b, &own));
    CHECK_PASS(cx, errs, elab_run(cx, b, &own));

    /* Elaboration may edit blocks and renumbers the body; the result must
     * still be valid SIR (invariant I7). */
    if (sir_verify(b, NULL) != 0) {
        own_free(&own);
        internal_verify_error(cx, b, "after drop elaboration");
        if (fatal)
            *fatal = true;
        return errs > 0 ? errs : 1;
    }

    errs += run_registered(cx, b, CP_AFTER_ELAB);

    memset(&rcx, 0, sizeof rcx);
    memset(&lf, 0, sizeof lf);
    {
        Arena *saved_b_arena = b->arena;
        Arena *rc_arena = b->arena ? arena_new() : NULL;

        if (rc_arena)
            b->arena = rc_arena;
        CHECK_PASS(cx, errs, regions_run(cx, b, &rcx, &lf));
        CHECK_PASS(cx, errs, conflict_run(cx, b, &rcx, &lf));
        b->arena = saved_b_arena;

        errs += run_registered(cx, b, CP_AFTER_CONFLICT);

        if (!cx->opt.skip_unsafe) {
            CHECK_PASS(cx, errs, unsafe_run(cx, b));
            CHECK_PASS(cx, errs, sendsync_run(cx, b));
        }
        CHECK_PASS(cx, errs, gcroots_run(cx, b));

        errs += run_registered(cx, b, CP_AFTER_UNSAFE);

        /* Facts for proof: built when the caller asks for them or when the
         * `--dump-facts` golden needs them. */
        if (out_facts || cx->opt.dump_facts) {
            size_t fb = err_count(cx);

            facts = facts_build(cx, b, &own, &lf);
            errs += (int)(err_count(cx) > fb ? err_count(cx) - fb : 0);
            if (out_facts)
                *out_facts = facts;
            if (cx->opt.dump_facts && facts)
                facts_dump(stdout, facts);
        }
        arena_free(rc_arena);
    }
    own_free(&own);

    /* Closure bodies are children; check them recursively with the parent's
     * loans visible through the upvar types. */
    for (i = 0; i < b->nclosures; i++) {
        SirBody *child = b->closures ? b->closures[i] : NULL;
        bool cfatal = false;
        int r;

        if (!child)
            continue;
        r = process_body(cx, child, NULL, false, &cfatal);
        if (r > 0)
            errs += r;
        if (cfatal && fatal)
            *fatal = true;
    }

    /* Top-level dumps: `sir_dump` and `explain_drops` print a body and its
     * closure children in their order (docs/sir.md "Dump formats"). */
    if (top) {
        if (cx->opt.dump_sir)
            sir_dump(stdout, b);
        if (cx->opt.explain_drops)
            explain_drops(stdout, b);
    }
    return errs;
}

/* Build one body and check it. On success *OUT_BODY is the SIR (also when
 * later passes reported borrow/ownership errors); on a build/verify failure
 * or a structurally fatal pass failure it stays NULL. *OUT_FACTS is filled
 * when the caller asks for facts. */
static int build_and_check(CheckCx *cx, const struct HirDef *fn,
                           SirBody **out_body, BodyFacts **out_facts) {
    size_t before, after_build;
    SirBody *body;
    bool fatal = false;
    int errs;

    if (out_body)
        *out_body = NULL;
    if (out_facts)
        *out_facts = NULL;
    if (!cx || !fn)
        return 1;
    before = err_count(cx);
    body = sir_build_fn(cx, fn);
    after_build = err_count(cx);
    if (!body) {
        if (after_build == before)
            internal_build_error(cx, fn);
        return 1;
    }
    errs = process_body(cx, body, out_facts, true, &fatal);
    if (after_build > before)
        errs += (int)(after_build - before);
    if (fatal) {
        if (out_facts)
            *out_facts = NULL;
        return errs > 0 ? errs : 1;
    }
    if (out_body)
        *out_body = body;
    return errs;
}

/* ---- the public entry points ---- */

int check_fn(CheckCx *cx, const struct HirDef *fn, BodyFacts **out) {
    bool own_sigs = false;
    SirBody *body = NULL;
    int errs;

    if (out)
        *out = NULL;
    if (!cx || !fn)
        return 1;
    if (!cx->sigs) {
        cx->sigs = map_new_ptr();
        own_sigs = true;
    }
    errs = build_and_check(cx, fn, &body, out);
    if (own_sigs) {
        map_free(cx->sigs);
        cx->sigs = NULL;
    }
    return errs;
}

typedef struct DefVec {
    const struct HirDef **v;
    size_t n, cap;
} DefVec;

/* Collect the top-level bodies of a unit in declaration order: functions,
 * methods, implementation operation bodies (when present as body-bearing
 * defs) and, only in `--test-mode`, test bodies. */
static void def_add(DefVec *v, const struct HirDef *d) {
    size_t i;

    if (!d)
        return;
    for (i = 0; i < v->n; i++)
        if (v->v[i] == d)
            return;
    vec_push(v, d);
}

static bool has_body(const struct HirDef *d) {
    if (!d || (d->flags & DF_FOREIGN))
        return false;
    if (d->kind != DK_FN && d->kind != DK_METHOD && d->kind != DK_TEST)
        return false;
    return d->as.fn.body != NULL;
}

static void collect_unit_bodies(const struct HirUnit *u, DefVec *out) {
    size_t i;
    uint32_t k;

    if (!u || !u->items.v)
        return;
    for (i = 0; i < u->items.n; i++) {
        const struct HirDef *d = u->items.v[i];

        if (!d)
            continue;
        if (d->kind == DK_FN || d->kind == DK_METHOD) {
            if (has_body(d))
                def_add(out, d);
        } else if (d->kind == DK_TEST) {
            if (u->test_mode && has_body(d))
                def_add(out, d);
        } else if (d->kind == DK_SATISFY) {
            for (k = 0; k < d->as.sat.ops.n; k++) {
                const struct HirDef *op = d->as.sat.ops.v ? d->as.sat.ops.v[k] : NULL;

                if (op && (op->kind == DK_FN || op->kind == DK_METHOD) && has_body(op))
                    def_add(out, op);
            }
        }
    }
}

static Arena *cx_arena(const CheckCx *cx) {
    if (cx && cx->s && cx->s->arena)
        return cx->s->arena;
    if (cx && cx->sema && cx->sema->arena)
        return cx->sema->arena;
    return NULL;
}

static void check_body_target_caps(CheckCx *cx, const SirBody *b) {
    uint32_t bi, ci;

    if (!cx || !b || !cx->sema || !cx->sema->opts.tcfg ||
        cx->sema->opts.tcfg->c_setjmp)
        return;
    for (bi = 0; bi < b->nblocks; bi++) {
        const SirTerm *t = &b->blocks[bi].term;

        if (!t || t->kind != TM_CALL || t->u.call.callee.kind != CL_INTRINSIC)
            continue;
        if (t->u.call.callee.intrinsic == (uint16_t)IN_SETJMP ||
            t->u.call.callee.intrinsic == (uint16_t)IN_LONGJMP) {
            const char *nm = t->u.call.callee.intrinsic == (uint16_t)IN_SETJMP
                                 ? "setjmp" : "longjmp";

            diag_add(cx->diags, SEV_ERROR, E_214, t->org.pos,
                     "use of '%s' requires target capability 'c_setjmp', which is disabled in this target",
                     nm);
        }
    }
    for (ci = 0; ci < b->nclosures; ci++)
        if (b->closures && b->closures[ci])
            check_body_target_caps(cx, b->closures[ci]);
}

int check_unit(CheckCx *cx, const struct HirUnit *u, SirUnit *out) {
    DefVec defs = { 0 };
    SirBody **bodies = NULL;
    BodyFacts **facts = NULL;
    Arena *ar = NULL;
    bool own_sigs = false;
    size_t n, i;
    int errs = 0;

    if (!cx || !u || !out)
        return 0;
    memset(out, 0, sizeof *out);
    out->unit = u;

    if (!cx->sigs) {
        cx->sigs = map_new_ptr();
        own_sigs = true;
    }

    collect_unit_bodies(u, &defs);
    n = defs.n;
    if (n) {
        if (n > SIZE_MAX / sizeof *bodies || n > SIZE_MAX / sizeof *facts)
            base_alloc_too_large("SirUnit bodies");
        ar = cx_arena(cx);
        if (ar) {
            bodies = (SirBody **)arena_alloc(ar, n * sizeof *bodies);
            facts = (BodyFacts **)arena_alloc(ar, n * sizeof *facts);
        } else {
            bodies = (SirBody **)xcalloc(n, sizeof *bodies);
            facts = (BodyFacts **)xcalloc(n, sizeof *facts);
        }
    }
    out->bodies = bodies;
    out->facts = facts;
    out->nbodies = 0;

    for (i = 0; i < n; i++) {
        SirBody *body = NULL;
        BodyFacts *bf = NULL;
        int r = build_and_check(cx, defs.v[i], &body, &bf);

        if (r > 0)
            errs += r;
        if (!body)
            continue;
        bodies[out->nbodies] = body;
        facts[out->nbodies] = bf;
        out->nbodies++;
        check_body_target_caps(cx, body);
    }

    {
        uint32_t ni = 0;
        const struct HirDef **idefs = iface_inline_imported(cx->sema, u, &ni);

        if (ni && ar) {
            const struct HirDef **idv = arena_alloc(ar, ni * sizeof *idv);
            SirBody **ibv = arena_alloc(ar, ni * sizeof *ibv);
            uint32_t outn = 0;
            Tc *tc = cx->sema ? tc_for_sema(cx->sema) : NULL;

            for (i = 0; i < ni; i++) {
                struct HirDef *md = (struct HirDef *)idefs[i];
                SirBody *ib;

                if (!md || !md->as.fn.body)
                    continue;
                if (tc && md->state != DS_BODY_DONE && md->state != DS_VALUE_DONE &&
                    md->state != DS_BODY_RESOLVING)
                    tc_check_fn_body(tc, md);
                if (md->state == DS_ERROR || !md->as.fn.body)
                    continue;
                ib = sir_build_body(cx, md);
                if (!ib)
                    continue;
                idv[outn] = md;
                ibv[outn] = ib;
                outn++;
            }
            out->ninline = outn;
            out->inline_defs = idv;
            out->inline_bodies = ibv;
        }
    }

    CHECK_PASS(cx, errs, unit_checks(cx, u));

    vec_free(&defs);
    if (own_sigs) {
        map_free(cx->sigs);
        cx->sigs = NULL;
    }
    return errs;
}

/* Lower one body without the borrow passes (build, verify, moves, elab;
 * diagnostics suppressed) for the lowering stage's imported generic bodies. The passes run
 * recursively over closure children so every child body is elaborated too. */
static bool body_build_only(CheckCx *cx, SirBody *b) {
    OwnInfo own;
    uint32_t i;

    if (!cx || !b)
        return false;
    (void)sir_number(b);
    if (sir_verify(b, NULL) != 0)
        return false;
    own = own_alloc(b);
    (void)moves_run(cx, b, &own);
    (void)elab_run(cx, b, &own);
    own_free(&own);
    if (sir_verify(b, NULL) != 0)
        return false;
    for (i = 0; i < b->nclosures; i++) {
        SirBody *child = b->closures ? b->closures[i] : NULL;

        if (child && !body_build_only(cx, child))
            return false;
    }
    return true;
}

SirBody *sir_build_body(CheckCx *cx, const struct HirDef *fn) {
    CheckCx tmp;
    Diags *sink;
    SirBody *body;

    if (!cx || !fn)
        return NULL;
    /* Diagnostics are suppressed: redirect them to a private sink and zero
     * the dump options for the duration of the build. */
    sink = diags_new(NULL);
    tmp = *cx;
    tmp.diags = sink;
    tmp.opt.dump_sir = false;
    tmp.opt.explain_drops = false;
    tmp.opt.dump_facts = false;
    tmp.opt.skip_unsafe = false;
    body = sir_build_fn(&tmp, fn);
    if (body && !body_build_only(&tmp, body))
        body = NULL;
    diags_free(sink);
    return body;
}

/* ---- the borrowck SemaPlugin and Stage row ---- */

/* Process-lifetime table of the CheckCx records created by the plugin, keyed
 * by Sema. The record itself lives in the Sema arena; the table only holds
 * pointers and is reachable for the life of the process (no fixed limit). */
typedef struct CxEntry {
    Sema *sema;
    CheckCx *cx;
} CxEntry;

static CxEntry *cx_entries;
static size_t ncx_entries, capcx_entries;

static void cx_register(CheckCx *cx) {
    size_t i;

    if (!cx)
        return;
    for (i = 0; i < ncx_entries; i++) {
        if (cx_entries[i].sema == cx->sema) {
            cx_entries[i].cx = cx;
            return;
        }
    }
    if (ncx_entries == capcx_entries) {
        size_t cap = capcx_entries ? capcx_entries * 2 : 4;

        cx_entries = (CxEntry *)xrealloc(cx_entries, cap * sizeof *cx_entries);
        capcx_entries = cap;
    }
    cx_entries[ncx_entries].sema = cx->sema;
    cx_entries[ncx_entries].cx = cx;
    ncx_entries++;
}

static CheckCx *cx_last(void) {
    return ncx_entries ? cx_entries[ncx_entries - 1].cx : NULL;
}

static void borrowck_install(Sema *s) {
    CheckCx *cx;

    if (!s)
        return;
    cx = (CheckCx *)arena_alloc(s->arena, sizeof *cx);
    if (!cx)
        return;
    memset(cx, 0, sizeof *cx);
    cx->sema = s;
    cx->diags = s->diags;
    cx->gen = gen_ctx(s);
    cx->tc = cx->gen ? cx->gen->tc : NULL;
    cx->sigs = NULL;
    /* The Session pointer and the dump options are attached by stage_check
     * (or by a direct caller of check_unit/check_fn). */
    check_register_gen_hooks(cx);
    cx_register(cx);
}

const SemaPlugin borrowck_plugin = { "borrowck", borrowck_install };

static HirUnit *stage_unit(Sema *sema, FileId root) {
    uint32_t i;

    if (!sema || !sema->units || !sema->nunits)
        return NULL;
    for (i = sema->nunits; i > 0; i--) {
        HirUnit *u = sema->units[i - 1];

        if (u && u->file == root)
            return u;
    }
    return sema->units[sema->nunits - 1];
}

static SirUnit g_last_sir;
static bool g_has_last_sir;

const SirUnit *check_last_sir(void) {
    return g_has_last_sir ? &g_last_sir : NULL;
}

/* The `borrowck` Stage row: run the borrow checker's checker on the session's unit after the
 * generics stage. In the parse-only stage pipeline no Sema has installed
 * `borrowck_plugin`, so there is no CheckCx and the row is a no-op. */
int stage_check_hu(Session *s, HirUnit *u) {
    CheckCx *cx;
    SirUnit su;
    Arena *saved_arena;
    Arena *tmp;
    size_t before, after;
    int rc;

    if (!s || !s->opt || !u)
        return 0;
    cx = cx_last();
    if (!cx || !cx->sema || err_count(cx) > 0)
        return 0;
    cx->s = s;
    cx->diags = cx->diags ? cx->diags : s->diags;
    cx->opt.dump_sir = s->opt->dump_sir;
    cx->opt.explain_drops = s->opt->explain_drops;
    cx->opt.dump_facts = s->opt->dump_facts;
    before = err_count(cx);
    memset(&su, 0, sizeof su);
    saved_arena = cx->sema->arena;
    tmp = arena_new();
    cx->sema->arena = tmp;
    rc = check_unit(cx, u, &su);
    cx->sema->arena = saved_arena;
    arena_free(tmp);
    after = err_count(cx);
    return rc != 0 || after > before ? 1 : 0;
}

int stage_check(Session *s, FileId root) {
    CheckCx *cx;
    HirUnit *u;
    size_t before, after;
    int rc;

    g_has_last_sir = false;
    if (!s || !s->opt)
        return 0;
    cx = cx_last();
    if (!cx || !cx->sema)
        return 0;
    /* Earlier stages already failed: nothing to check and the diagnostics
     * are printed by the caller. */
    if (err_count(cx) > 0)
        return 0;
    u = stage_unit(cx->sema, root);
    if (!u)
        return 0;

    cx->s = s;
    cx->diags = cx->diags ? cx->diags : s->diags;
    cx->opt.dump_sir = s->opt->dump_sir;
    cx->opt.explain_drops = s->opt->explain_drops;
    cx->opt.dump_facts = s->opt->dump_facts;

    before = err_count(cx);
    memset(&g_last_sir, 0, sizeof g_last_sir);
    rc = check_unit(cx, u, &g_last_sir);
    g_has_last_sir = (rc == 0);
    after = err_count(cx);
    return rc != 0 || after > before ? 1 : 0;
}
