#include "sema/tc.h"

#include <string.h>

#include "base/codes.h"
#include "syntax/ast.h"

/* M3b B45: lifetime parameter use (Q205, Requirement 53). */

static bool life_is(const Region *r, Sym name) {
    return r && r->k == RG_NAMED && r->name == name;
}

static const Type *field_type(const HirDef *f) {
    if (!f)
        return NULL;
    if (f->ty)
        return f->ty;
    if (f->kind == DK_FIELD && f->as.field.ty)
        return f->as.field.ty->ty;
    return NULL;
}

static bool ty_uses(const Type *t, Sym name) {
    t = ty_prune(t);
    if (!t)
        return false;
    switch (t->kind) {
    case TY_REF:
    case TY_MUT:
    case TY_SLICE:
    case TY_SLICE_MUT:
    case TY_STR:
    case TY_DYN:
        if (life_is(t->rg, name))
            return true;
        break;
    case TY_ADT:
        for (uint32_t i = 0; i < t->nrg; i++)
            if (life_is(t->rgs[i], name))
                return true;
        break;
    default:
        break;
    }
    if (ty_uses(t->elem, name))
        return true;
    for (uint32_t i = 0; i < t->n; i++)
        if (t->kids && ty_uses(t->kids[i], name))
            return true;
    return false;
}

static bool item_uses(const HirItem *it, Sym name) {
    if (it->kind == DK_STRUCT) {
        for (uint32_t i = 0; i < it->as.agg.fields.n; i++)
            if (ty_uses(field_type(it->as.agg.fields.v[i]), name))
                return true;
        return false;
    }
    if (it->kind == DK_ENUM) {
        for (uint32_t i = 0; i < it->as.en.variants.n; i++) {
            const HirDef *v = it->as.en.variants.v[i];

            if (!v || v->kind != DK_VARIANT)
                continue;
            for (uint32_t k = 0; k < v->as.variant.payload.n; k++) {
                const HirTy *ht = v->as.variant.payload.v[k];

                if (ht && ty_uses(ht->ty, name))
                    return true;
            }
        }
    }
    return false;
}

static const HirDefs *gen_params(const HirDef *it) {
    switch (it->kind) {
    case DK_STRUCT:
        return &it->as.agg.gen.params;
    case DK_ENUM:
        return &it->as.en.gen.params;
    default:
        return NULL;
    }
}

/* The two declarations whose fields cannot show their lifetime use (Q205):
   the prelude marker `Held(a, T)` itself, which has no data and exists only
   to name an unused lifetime, and an intrinsic type declaration (`struct
   Task(s, R);`, Q157) whose representation and satisfactions belong to the
   compiler, so the source has no field list to inspect.  Without this the
   diagnostic fired on the prelude while elaborating any `Held(a, T)` field
   (E332 at core.craft:54) and on any mention of `Task`. */
static bool fields_opaque(const Tc *tc, const HirItem *it) {
    const Module *m = it && it->unit ? it->unit->mod : NULL;
    const char *root = m ? m->root : NULL;

    if (it->ast && (it->ast->flags & NF_INTRINSIC))
        return true;
    if (!root || strcmp(root, "prelude") != 0)
        return false;
    return strcmp(tyctx_sym_str(tc->tctx, it->name), "Held") == 0;
}

void lifetime_use_check(Tc *tc, HirItem *it) {
    const HirDefs *ps;
    const char *tn;

    if (!tc || !it)
        return;
    if (fields_opaque(tc, it))
        return;
    ps = gen_params(it);
    if (!ps)
        return;
    tn = tyctx_sym_str(tc->tctx, it->name);
    for (uint32_t i = 0; i < ps->n; i++) {
        const HirDef *p = ps->v[i];
        const char *pn;

        if (!p || p->kind != DK_LPARAM)
            continue;
        if (item_uses(it, p->name))
            continue;
        pn = tyctx_sym_str(tc->tctx, p->name);
        (void)tc_err(tc, p->pos, E_332,
                     "lifetime parameter '%s' is not used by any field of "
                     "'%s' (use Held(%s, T) for a lifetime with no borrow "
                     "field)", pn, tn, pn);
    }
}
