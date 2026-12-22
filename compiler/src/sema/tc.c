#include "sema/tc.h"

#include <stdarg.h>
#include <stdlib.h>

#include "base/codes.h"
#include "sema/sema.h"
#include "sema/tc_chain.h"
#include "sema/sugar.h"
#include "sema/traits.h"

/* Error suppression is the TF_HAS_ERR flag on TY_ERR: unify.c accepts any type
   containing it and every checker returns TY_ERR unchanged, so one failure in an
   expression does not produce a second diagnostic further out. tc_err only
   counts and reports. */
#define TC_FMT_BUF 512

/* ---- TcGenHooks defaults: typeck installs none, generics replaces the table ---- */

static bool gen_check_item(void *self, Tc *tc, HirItem *it) {
    (void)self;
    (void)tc;
    (void)it;
    return false;   /* generic items are skipped until generics */
}

static const Type *gen_call(void *self, Tc *tc, HirExpr *call, const Expect *ex) {
    (void)self;
    (void)ex;
    return tc_err(tc, call ? call->pos : (Pos){ 0, 0 }, E_399,
                  "call to generic code is not implemented yet");
}

static const Type *gen_ctor_dyn(void *self, Tc *tc, HirTy *t) {
    (void)self;
    return tc_err(tc, t ? t->pos : (Pos){ 0, 0 }, E_399,
                  "dynamic type constructor is not implemented yet");
}

static const Type *gen_param_use(void *self, Tc *tc, HirExpr *e, ParamUse use, const Type *recv) {
    (void)self;
    (void)use;
    (void)recv;
    return tc_err(tc, e ? e->pos : (Pos){ 0, 0 }, E_399,
                  "use of a type parameter is not implemented yet");
}

static const Type *gen_req_op_default(void *self, Tc *tc, HirExpr *e) {
    (void)self;
    (void)tc;
    (void)e;
    return NULL;
}

static const Type *gen_type_app_call_default(void *self, Tc *tc, HirExpr *e,
                                             const Type *head_ty, const Expect *ex) {
    (void)self;
    (void)tc;
    (void)e;
    (void)head_ty;
    (void)ex;
    return NULL;
}

static const Type *gen_type_app_value_default(void *self, Tc *tc, HirExpr *e,
                                              const Type *head_ty, const Expect *ex) {
    (void)self;
    (void)tc;
    (void)e;
    (void)head_ty;
    (void)ex;
    return NULL;
}

static const TcGenHooks gen_default = {
    NULL, gen_check_item, gen_call, gen_ctor_dyn, gen_param_use, gen_req_op_default,
    gen_type_app_call_default, gen_type_app_value_default
};

/* the vec/mask method table lives behind a Sym-only lookup, so it needs
   the unit's interner to turn its fixed method names into symbols. */
Interner *tc_vec_interner;

/* ---- lifecycle ---- */

/* Names and Diags live in Sema; they are passed in so this file does not need
   the Sema definition. */
Tc *tc_new(Sema *sema, TyCtx *tctx, Interner *names, Diags *diags) {
    Tc *tc = xcalloc(1, sizeof *tc);

    tc->sema = sema;
    tc->tctx = tctx;
    tc->names = names;
    tc->diags = diags;
    sat_simple_install(tc);
    tc->gen = &gen_default;
    tc_vec_interner = names;
    return tc;
}

/* Tc owns the scope stack and the current Infer. */
void tc_free(Tc *tc) {
    if (!tc)
        return;
    while (tc->scope)
        tc_scope_pop(tc);
    if (tc->infer)
        infer_free(tc->infer);
    free(tc->defer_agg);
    free(tc);
}

/* ---- scope stack ---- */

void tc_scope_push(Tc *tc) {
    TcScope *s = xcalloc(1, sizeof *s);

    s->parent = tc->scope;
    tc->scope = s;
}

void tc_scope_pop(Tc *tc) {
    TcScope *s = tc->scope;

    if (!s)
        return;
    vec_free(&s->locals);
    tc->scope = s->parent;
    free(s);
}

void tc_scope_bind(Tc *tc, HirDef *local) {
    if (!local)
        return;
    if (!tc->scope)
        tc_scope_push(tc);
    vec_push(&tc->scope->locals, local);
}

HirDef *tc_scope_find(const Tc *tc, Sym name) {
    for (const TcScope *s = tc->scope; s; s = s->parent)
        for (size_t i = s->locals.n; i-- > 0;)
            if (s->locals.v[i] && s->locals.v[i]->name == name)
                return s->locals.v[i];
    return NULL;
}

HirDef *tc_scope_find_cap(const Tc *tc, const Type *want) {
    want = ty_prune(want);
    if (!want)
        return NULL;
    for (const TcScope *s = tc->scope; s; s = s->parent) {
        for (size_t i = s->locals.n; i-- > 0;) {
            HirDef *d = s->locals.v[i];
            const Type *dt;

            if (!d || !(d->flags & DF_USING) || !d->ty)
                continue;
            dt = ty_prune(d->ty);
            if (dt == want || (dt->shape && want->shape && dt->shape == want->shape))
                return d;
            /* Allow dyn_mut(R) in scope to satisfy dyn_ref(R) requirement. */
            if (want->kind == TY_DYN && dt->kind == TY_DYN &&
                want->aux == 0 && dt->aux == 1 && want->n == dt->n) {
                bool same = true;
                for (uint32_t k = 0; k < want->n; k++) {
                    if (ty_prune(want->kids[k]) != ty_prune(dt->kids[k])) {
                        same = false;
                        break;
                    }
                }
                if (same)
                    return d;
            }
        }
    }
    return NULL;
}

/* ---- diagnostics ---- */

/* A warning carries no error count: the program is still accepted, but the
   diagnostic is reported (E303 is a warning per spec §15.2 / §8.4). */
void tc_warn(Tc *tc, Pos at, unsigned code, const char *fmt, ...) {
    char buf[TC_FMT_BUF];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (tc->diags)
        diag_add(tc->diags, SEV_WARNING, code, at, "%s", buf);
}

/* The one reporting path: count the error, add the diagnostic, and attach the
   expansion chain of `hyg` (the caller's cur_hyg, or a child's own stamp). */
static const Type *tc_verr(Tc *tc, uint32_t hyg, Pos at, unsigned code,
                           const char *fmt, va_list ap) {
    char buf[TC_FMT_BUF];

    vsnprintf(buf, sizeof buf, fmt, ap);
    tc->errors++;
    if (tc->diags) {
        DiagId id = diag_add(tc->diags, SEV_ERROR, code, at, "%s", buf);

        if (hyg != 0 && tc->sema)
            sema_note_chain(tc->sema, id, hyg);
    }
    return tc->tctx ? ty_err(tc->tctx) : NULL;
}

const Type *tc_err(Tc *tc, Pos at, unsigned code, const char *fmt, ...) {
    va_list ap;
    const Type *t;

    va_start(ap, fmt);
    t = tc_verr(tc, tc ? tc->cur_hyg : 0, at, code, fmt, ap);
    va_end(ap);
    return t;
}

const Type *tc_err_child(Tc *tc, uint32_t hyg, Pos at, unsigned code,
                         const char *fmt, ...) {
    va_list ap;
    const Type *t;

    va_start(ap, fmt);
    t = tc_verr(tc, hyg ? hyg : (tc ? tc->cur_hyg : 0), at, code, fmt, ap);
    va_end(ap);
    return t;
}

/* `infer_unify` reports E300 through diag_add, so a mismatch on
   spliced code arrived without the expansion chain tc_err attaches. The
   Infer holds only TyCtx and Diags, never the Tc that owns it; this wrapper
   sees both. Attach the chain only to a diagnostic the unify itself added
   (diag_last moved), so a mismatch already reported deeper is not given a
   second, duplicated chain, and the notes ride the same cur_hyg the
   check_expr / tc_coerce frames publish. */
bool tc_unify(Tc *tc, const Type *a, const Type *b, InferOrigin o) {
    Diags *d = tc ? tc->diags : NULL;
    DiagId before = d ? diag_last(d) : DIAG_NONE;
    bool ok = infer_unify(tc ? tc->infer : NULL, a, b, o);

    if (!ok && d && tc->sema && tc->cur_hyg != 0) {
        DiagId id = diag_last(d);

        if (id != before)
            sema_note_chain(tc->sema, id, tc->cur_hyg);
    }
    return ok;
}

static const char *what_or(const char *what) {
    return what && *what ? what : "the type";
}

bool tc_require_zeroable(Tc *tc, const Type *t, Pos at, const char *what) {
    const Type *u = ty_prune(t);
    char ts[192];

    if (!u || u->kind == TY_ERR || u->kind == TY_VAR)
        return true;
    if (ty_is_zeroable(tc->tctx, u))
        return true;
    ty_str_buf(tc->tctx, u, ts, sizeof ts);
    tc_err(tc, at, E_301, "%s has type '%s', which is not Zeroable", what_or(what), ts);
    return false;
}

bool tc_require_plain(Tc *tc, const Type *t, Pos at, const char *what) {
    const Type *u = ty_prune(t);
    char ts[192];

    if (!u || u->kind == TY_ERR || u->kind == TY_VAR)
        return true;
    if (ty_is_plain_value(u))
        return true;
    ty_str_buf(tc->tctx, u, ts, sizeof ts);
    tc_err(tc, at, E_305,
           "%s has type '%s', which is not a plain value; write the intended "
           "ownership or borrow type", what_or(what), ts);
    return false;
}

/* ---- generic parameter routing ---- */

static bool is_param(const Type *t) {
    t = ty_prune(t);
    return t && t->kind == TY_PARAM;
}

const Type *tc_param_route(Tc *tc, HirExpr *e, ParamUse use, const Type *recv) {
    const Type *t;

    if (!tc->gen || !tc->gen->param_use)
        return NULL;
    t = ty_prune(recv ? recv : (e ? e->ty : NULL));
    if (!t || (t->flags & TF_HAS_ERR))
        return NULL;
    if (t->kind == TY_PARAM)
        return tc->gen->param_use(tc->gen->self, tc, e, use, t);
    if (t->kind == TY_REF || t->kind == TY_MUT ||
        t->kind == TY_SLICE || t->kind == TY_SLICE_MUT) {
        if (is_param(t->elem))
            return tc->gen->param_use(tc->gen->self, tc, e, use, recv ? recv : t);
    }
    return NULL;
}

/* ---- hook registration ---- */

void tc_set_gen_hooks(Tc *tc, const TcGenHooks *h) {
    tc->gen = h ? h : &gen_default;
}

/* typer.h declares this seam for generics (generics request R1). generics installs the
   requirement-table host here with sat_host_install; sat_simple_host stays the
   level-0 answer until then. */
void tc_set_sat_host(Tc *tc, const SatHost *h) {
    tc->sat = h;
}

void tc_set_dyn_hooks(Tc *tc, const DynHooks *h) {
    tc->dyn = h;
}

void tc_set_genv(Tc *tc, void *genv) {
    tc->genv = genv;
}

void *tc_genv(const Tc *tc) {
    return tc->genv;
}

/* ---- dispatch-table fallbacks ---- */

/* An unimplemented kind (typeck/typeck row not landed yet) must leave its reachable
   sub-expressions typed: hir_verify_core aborts on the first untyped node, so
   an unimplemented feature would crash instead of reporting. */
static void poison_expr(Tc *tc, HirExpr *e) {
    uint32_t i;

    if (!e || !tc->tctx)
        return;
    if (e->a) poison_expr(tc, e->a);
    if (e->b) poison_expr(tc, e->b);
    if (e->c) poison_expr(tc, e->c);
    for (i = 0; i < e->list.n; i++)
        poison_expr(tc, e->list.v[i]);
    for (i = 0; i < e->narms; i++) {
        if (e->arms[i].guard) poison_expr(tc, e->arms[i].guard);
        if (e->arms[i].body) poison_expr(tc, e->arms[i].body);
    }
    if (e->block && e->block->tail)
        poison_expr(tc, e->block->tail);
    if (!e->ty)
        e->ty = ty_err(tc->tctx);
}

static const Type *unimpl_expr(Tc *tc, HirExpr *e, const Expect *ex) {
    (void)ex;
    poison_expr(tc, e);
    return tc_err(tc, e ? e->pos : (Pos){ 0, 0 }, E_399, "construct not implemented yet");
}

static const Type *unimpl_stmt(Tc *tc, HirStmt *st, const Expect *ex) {
    (void)ex;
    return tc_err(tc, st ? st->pos : (Pos){ 0, 0 }, E_399, "construct not implemented yet");
}

static const Type *unimpl_let(Tc *tc, HirStmt *st, const Expect *ex) {
    (void)ex;
    return tc_err(tc, st ? st->pos : (Pos){ 0, 0 }, E_399,
                  "destructuring declaration is not implemented yet");
}

static const TcRow row_unimpl_expr = { 0, TC_EXPR, { .expr = unimpl_expr } };
static const TcRow row_unimpl_stmt = { 0, TC_STMT, { .stmt = unimpl_stmt } };
static const TcRow row_unimpl_let = { 0, TC_SLOT, { .let_pat = unimpl_let } };
static const TcRow row_unimpl_slot = { 0, TC_SLOT, { .expr = unimpl_expr } };

/* Rows are sentinel-terminated by a NULL fn.expr (stub_c.c/stub_d.c). */
static const TcRow *find_row(const TcRow *rows, uint32_t kind, uint8_t domain) {
    for (const TcRow *r = rows; r && r->fn.expr; r++)
        if (r->domain == domain && r->kind == kind)
            return r;
    return NULL;
}

const TcRow *tc_row_expr(Tc *tc, uint32_t kind) {
    const TcRow *r = find_row(tc_rows_c, kind, TC_EXPR);

    (void)tc;
    if (!r)
        r = find_row(tc_rows_d, kind, TC_EXPR);
    return r ? r : &row_unimpl_expr;
}

const TcRow *tc_row_stmt(Tc *tc, uint32_t kind) {
    const TcRow *r = find_row(tc_rows_c, kind, TC_STMT);

    (void)tc;
    if (!r)
        r = find_row(tc_rows_d, kind, TC_STMT);
    return r ? r : &row_unimpl_stmt;
}

const TcRow *tc_slot(Tc *tc, uint32_t slot) {
    const TcRow *r = find_row(tc_rows_c, slot, TC_SLOT);

    (void)tc;
    if (!r)
        r = find_row(tc_rows_d, slot, TC_SLOT);
    if (r)
        return r;
    return slot == TC_SLOT_LET_PAT ? &row_unimpl_let : &row_unimpl_slot;
}

/* ---- extension registries ---- */

typedef struct TcReg { uint32_t key; ExtCheck fn; } TcReg;

static TcReg *ext_reg;
static size_t ext_n, ext_cap;
static TcReg *other_reg;
static size_t other_n, other_cap;

static void reg_set(TcReg **reg, size_t *n, size_t *cap, uint32_t key, ExtCheck fn) {
    for (size_t i = 0; i < *n; i++)
        if ((*reg)[i].key == key) {
            (*reg)[i].fn = fn;
            return;
        }
    if (*n == *cap) {
        *cap = *cap ? *cap * 2 : 8;
        *reg = xrealloc(*reg, *cap * sizeof **reg);
    }
    (*reg)[*n].key = key;
    (*reg)[*n].fn = fn;
    (*n)++;
}

static ExtCheck reg_find(const TcReg *reg, size_t n, uint32_t key) {
    for (size_t i = 0; i < n; i++)
        if (reg[i].key == key && reg[i].fn)
            return reg[i].fn;
    return NULL;
}

void tc_register_ext(uint32_t kind, ExtCheck f) {
    reg_set(&ext_reg, &ext_n, &ext_cap, kind, f);
}

void tc_register_other(uint32_t ast_kind, ExtCheck f) {
    reg_set(&other_reg, &other_n, &other_cap, ast_kind, f);
}

ExtCheck tc_ext_find(uint32_t kind) {
    return reg_find(ext_reg, ext_n, kind);
}

ExtCheck tc_other_find(uint32_t ast_kind) {
    return reg_find(other_reg, other_n, ast_kind);
}

/* ---- constant-constructor predicate (Q143, conc) ---- */

static bool (*const_ctor)(const HirDef *callee);

void tc_set_const_ctor(Tc *tc, bool (*is_ctor)(const HirDef *callee)) {
    (void)tc;   /* Tc has no slot; the registry is process-wide like the two above */
    const_ctor = is_ctor;
}

bool tc_is_const_ctor(const HirDef *callee) {
    return const_ctor ? const_ctor(callee) : false;
}
