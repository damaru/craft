#include "sema/pat_int.h"

#include <string.h>
#include "syntax/ast.h"

#include "base/codes.h"

/* typeck C03: variant patterns (language.md §4.3b, §4.3c).
   pat_check has already peeled the scrutinee's binding mode (Q124), so
   cx->scrut is the enum type and cx->mode is the mode binders take.
   An HP_VARIANT with no fields is a unit variant; HP_BIND is a plain binder
   and never reaches this checker. A payload erased as `void` takes no value,
   so `Ok` and `Ok(_)` both match a `void` payload, and a binding there is
   the same E319 as giving a value to a `void` payload at construction. */

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

static bool void_ty(const Type *t) {
    t = ty_prune(t);
    return t && t->kind == TY_PRIM && t->prim == P_VOID;
}

static uint32_t variant_at(const HirDef *en, const HirDef *v) {
    for (uint32_t i = 0; i < en->as.en.variants.n; i++)
        if (en->as.en.variants.v[i] == v)
            return i;
    return UINT32_MAX;
}

/* The payload type at raw position k, with the enum instance substituted.
   variant.c has the same substitution in its static payload_ty; no declared
   counterpart exists yet (reported with this task). */
static const Type *payload_ty(Tc *tc, const Type *inst, const HirDef *v,
                              uint32_t k) {
    HirTy *ht;
    const Type *raw;
    TySubst sub;

    if (!v || v->kind != DK_VARIANT || k >= v->as.variant.payload.n)
        return NULL;
    ht = v->as.variant.payload.v[k];
    raw = ht ? ht->ty : NULL;
    if (!raw)
        return NULL;
    if (!inst || inst->kind != TY_ADT)
        return raw;
    memset(&sub, 0, sizeof sub);
    sub.types = inst->kids;
    sub.ntypes = inst->n;
    sub.rgs = inst->rgs;
    sub.nrgs = inst->nrg;
    sub.consts = inst->cargs;
    sub.nconsts = inst->nct;
    return ty_subst(tc->tctx, raw, &sub);
}

static const Type *check_sub(PatCx *cx, HirPat *kid, const Type *ty) {
    PatCx sub = *cx;
    const Type *r;

    if (!kid)
        return ty;
    sub.scrut = ty;
    sub.refutable = false;
    sub.payload_bind = true;
    r = pat_check(&sub, kid);
    if (!kid->ty)
        kid->ty = r ? r : ty_err(cx->tc->tctx);
    return kid->ty;
}

/* Type every child against TY_ERR so that no pattern is left untyped when
   the variant itself cannot be resolved. */
static const Type *err_kids(PatCx *cx, HirPat *p) {
    const Type *e = ty_err(cx->tc->tctx);

    for (uint32_t i = 0; i < p->n; i++) {
        if (!p->kids[i])
            continue;
        (void)check_sub(cx, p->kids[i], e);
        if (!p->kids[i]->ty)
            p->kids[i]->ty = e;
    }
    p->ty = e;
    return e;
}

const Type *pat_check_variant(PatCx *cx, HirPat *p) {
    Tc *tc;
    TyCtx *tctx;
    const TyHost *h;
    const HirDef *v, *en;
    const Type *scrut;
    const char *vn;
    uint32_t idx, nt, nf, nmap;
    bool total = false, bad = false;

    if (!cx || !cx->tc || !p)
        return NULL;
    tc = cx->tc;
    tctx = tc->tctx;
    p->ty = ty_err(tctx);

    if (p->kind != HP_VARIANT && p->kind != HP_BIND) {
        (void)tc_err(tc, p->pos, E_399,
                     "variant pattern checker got pattern kind %u", p->kind);
        return err_kids(cx, p);
    }

    v = p->def;
    vn = (p->ast && p->ast->name) ? tyctx_sym_str(tctx, p->ast->name)
                                  : (v ? tyctx_sym_str(tctx, v->name) : "?");
    if (!v) {
        (void)tc_err(tc, p->pos, E_200, "unknown variant '%s' in pattern", vn);
        return err_kids(cx, p);
    }
    if (v->kind != DK_VARIANT) {
        (void)tc_err(tc, p->pos, E_300,
                     "'%s' does not name an enum variant", vn);
        return err_kids(cx, p);
    }

    en = genh_canon_def(v->parent);
    if (!en || en->kind != DK_ENUM) {
        (void)tc_err(tc, p->pos, E_399,
                     "variant '%s' has no enclosing enum declaration", vn);
        return err_kids(cx, p);
    }
    if (v->parent != en) {
        uint32_t vi;

        for (vi = 0; vi < en->as.en.variants.n; vi++)
            if (en->as.en.variants.v[vi] &&
                en->as.en.variants.v[vi]->name == v->name) {
                v = en->as.en.variants.v[vi];
                break;
            }
        p->def = (HirDef *)v;
    }
    if (!en->ty)
        (void)tc_item_enum(tc, (HirDef *)en);

    scrut = cx->scrut ? ty_prune(cx->scrut) : NULL;
    if (!scrut || has_err(scrut))
        return err_kids(cx, p);
    if (scrut->kind != TY_ADT || !scrut->decl) {
        char ts[192];

        ty_str_buf(tctx, scrut, ts, sizeof ts);
        (void)tc_err(tc, p->pos, E_300,
                     "a variant pattern needs an enum, found '%s'", ts);
        return err_kids(cx, p);
    }
    {
        const HirDef *sd = scrut->decl;

        if (sd->kind != DK_ENUM) {
            char ts[192];

            ty_str_buf(tctx, scrut, ts, sizeof ts);
            (void)tc_err(tc, p->pos, E_300,
                         "a variant pattern needs an enum, found '%s'", ts);
            return err_kids(cx, p);
        }
        if (sd != en && !(sd->ast == en->ast && sd->name == en->name)) {
            char ts[192];

            ty_str_buf(tctx, scrut, ts, sizeof ts);
            (void)tc_err(tc, p->pos, E_300,
                         "variant '%s' is not a variant of '%s'", vn, ts);
            return err_kids(cx, p);
        }
    }

    idx = variant_at(en, v);
    if (idx == UINT32_MAX) {
        (void)tc_err(tc, p->pos, E_399,
                     "variant '%s' is not declared in its own enum", vn);
        return err_kids(cx, p);
    }

    h = tyctx_host(tctx);
    nt = v->as.variant.payload.n;
    nf = h ? h->variant_nfields(h->self, scrut, idx) : nt;
    /* `void` payloads take no value, so a written argument may address either
       the erased payload list or every raw position (with `_` for `void`). */
    total = (p->n == nt && nt != nf);
    nmap = total ? nt : nf;

    if (p->n != nmap) {
        (void)tc_err(tc, p->pos, E_300,
                     "variant '%s' expects %u payload value%s, found %u",
                     vn, (unsigned)nf, nf == 1 ? "" : "s", (unsigned)p->n);
        bad = true;
    }

    for (uint32_t i = 0; i < p->n; i++) {
        const Type *st = NULL;

        if (!p->kids[i])
            continue;
        if (i < nmap) {
            if (total)
                st = payload_ty(tc, scrut, v, i);
            else if (h)
                st = h->variant_field(h->self, scrut, idx, i);
        }
        if (!st)
            st = ty_err(tctx);
        if (total && i < nt && void_ty(st)) {
            if (p->kids[i]->kind != HP_WILD) {
                (void)tc_err(tc, p->kids[i]->pos, E_319,
                             "variant '%s' has a 'void' payload; it takes no value for it",
                             vn);
                bad = true;
            }
            /* A value written for an erased `void` payload is E319; type it
               anyway so hir_verify_core does not abort on the untyped
               literal inside the rejected subpattern. */
            if (p->kids[i]->lit && !p->kids[i]->lit->ty)
                (void)check_expr(tc, p->kids[i]->lit, NULL);
            p->kids[i]->ty = st;
            continue;
        }
        (void)check_sub(cx, p->kids[i], st);
    }

    cx->refutable = true;
    p->ty = bad ? ty_err(tctx) : scrut;
    return p->ty;
}
