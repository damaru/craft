#include "sema/infer_int.h"

#include "base/codes.h"

/* typeck A10: Robinson unification over TY_VAR cells. Regions are not part of
   unification (Requirement 4): a fast path compares the region-erased `shape`
   pointers, and the structural walk below compares only type arguments, const
   arguments and the function flags. A binding is kept in TyVar.bound, so the
   walk never allocates a new Type. */

typedef enum URes { U_OK, U_MISMATCH, U_REPORTED } URes;

static URes unify(Infer *in, const Type *a, const Type *b, InferOrigin o);

/* Bind the variable v to the pruned type t, checking the kind restriction of
   VK_INT/VK_FLOAT and the occurs check. The more general of two variables is
   always the one bound, so a later concrete type still has to implement a
   literal variable's kind. */
static URes bind_var(Infer *in, const Type *v, const Type *t, InferOrigin o) {
    char vs[192], ts[192];

    v = ty_prune(v);
    t = ty_prune(t);
    if (v == t)
        return U_OK;

    if (t->kind == TY_VAR) {
        VarKind vk = v->var->vk, tk = t->var->vk;

        if (vk != VK_GENERAL && tk == VK_GENERAL)
            return bind_var(in, t, v, o);
        if ((vk == VK_INT && tk == VK_FLOAT) || (vk == VK_FLOAT && tk == VK_INT))
            return U_MISMATCH;
        v->var->bound = t;
        return U_OK;
    }

    switch (v->var->vk) {
    case VK_GENERAL:
        break;
    case VK_INT:
        if (!ty_is_int(t))
            return U_MISMATCH;
        break;
    case VK_FLOAT:
        if (!ty_is_float(t))
            return U_MISMATCH;
        break;
    }

    if (ty_occurs(v, t)) {
        ty_str_buf(in->tc, v, vs, sizeof vs);
        ty_str_buf(in->tc, t, ts, sizeof ts);
        if (in->d) {
            if (o.what && *o.what)
                diag_add(in->d, SEV_ERROR, E_312, o.at,
                         "%s: infinite type: '%s' occurs in '%s'", o.what, vs, ts);
            else
                diag_add(in->d, SEV_ERROR, E_312, o.at,
                         "infinite type: '%s' occurs in '%s'", vs, ts);
        }
        return U_REPORTED;
    }
    v->var->bound = t;
    return U_OK;
}

/* Const terms unify like variables: a CONST_VAR binds to the other term,
   matching values and parameters compare structurally, and neutral normal
   forms compare by their interned pointer (their normal form is already the
   canonical representation). */
static URes unify_const(Infer *in, const ConstTerm *a, const ConstTerm *b) {
    a = cterm_prune(in->tc, a);
    b = cterm_prune(in->tc, b);
    if (a == b)
        return U_OK;
    if (!a || !b)
        return U_MISMATCH;
    if (a->k == CONST_VAR)
        return cterm_bind(in->tc, a, b) ? U_OK : U_MISMATCH;
    if (b->k == CONST_VAR)
        return cterm_bind(in->tc, b, a) ? U_OK : U_MISMATCH;
    if (a->k != b->k)
        return U_MISMATCH;
    switch (a->k) {
    case CONST_VAL:
        return a->val == b->val ? U_OK : U_MISMATCH;
    case CONST_PARAM:
        return a->decl == b->decl && a->idx == b->idx ? U_OK : U_MISMATCH;
    case CONST_NEUTRAL:
        return a == b ? U_OK : U_MISMATCH;
    case CONST_VAR:
        break;
    }
    return U_MISMATCH;
}

static URes unify_consts(Infer *in, const ConstTerm *const *a, const ConstTerm *const *b,
                         uint32_t n) {
    for (uint32_t i = 0; i < n; i++) {
        URes r = unify_const(in, a ? a[i] : NULL, b ? b[i] : NULL);
        if (r != U_OK)
            return r;
    }
    return U_OK;
}

static URes unify_kids(Infer *in, const Type *a, const Type *b, InferOrigin o) {
    for (uint32_t i = 0; i < a->n; i++) {
        URes r = unify(in, a->kids[i], b->kids[i], o);
        if (r != U_OK)
            return r;
    }
    return U_OK;
}

static URes unify_elem(Infer *in, const Type *a, const Type *b, InferOrigin o) {
    return unify(in, a->elem, b->elem, o);
}

static URes unify(Infer *in, const Type *a, const Type *b, InferOrigin o) {
    a = ty_prune(a);
    b = ty_prune(b);
    if (a == b)
        return U_OK;
    if (!a || !b)
        return U_MISMATCH;

    /* TY_ERR absorbs: a type that already failed keeps an expression quiet.
       Binding a variable to it propagates the suppression.

       ST-C3: the fast path must not bypass the occurs check. `b` can contain
       the very variable it is bound to (`?0` against `(?0, err)`), and the
       resulting cyclic Type graph makes every later walk of it - ty_zonk,
       ty_occurs, ty_prune chains, is_held - recurse without bound, so the
       compiler never returns. A cycle is not an acceptable cost of keeping a
       failed expression quiet, and E312 here would only repeat a diagnostic
       that already fired, so the variable is bound to the error type instead:
       the suppression still propagates and nothing can recurse into itself. */
    if ((a->flags | b->flags) & TF_HAS_ERR) {
        if (a->kind == TY_VAR)
            a->var->bound = ty_occurs(a, b) ? ty_err(in->tc) : b;
        else if (b->kind == TY_VAR)
            b->var->bound = ty_occurs(b, a) ? ty_err(in->tc) : a;
        return U_OK;
    }

    if (a->kind == TY_VAR)
        return bind_var(in, a, b, o);
    if (b->kind == TY_VAR)
        return bind_var(in, b, a, o);

    if (a->shape == b->shape)
        return U_OK;
    if (a->kind != b->kind)
        return U_MISMATCH;

    switch (a->kind) {
    case TY_ERR:
        return U_OK;

    case TY_PRIM:
        return a->prim == b->prim ? U_OK : U_MISMATCH;

    case TY_STR:
        return U_MISMATCH;                 /* regions only, and shapes differed */

    case TY_PTR:
    case TY_CONST:
    case TY_OWN:
    case TY_GC:
        return unify_elem(in, a, b, o);

    case TY_REF:
    case TY_MUT:
    case TY_SLICE:
    case TY_SLICE_MUT:
        return unify_elem(in, a, b, o);    /* regions ignored */

    case TY_ARRAY: {
        URes lr = unify_const(in, a->len, b->len);
        if (lr != U_OK)
            return lr;
        return unify_elem(in, a, b, o);
    }

    case TY_VEC: {
        URes lr = unify_const(in, a->len, b->len);
        if (lr != U_OK)
            return lr;
        return unify_elem(in, a, b, o);
    }

    case TY_MASK:
        return unify_const(in, a->len, b->len);

    case TY_TUPLE:
        if (a->n != b->n)
            return U_MISMATCH;
        return unify_kids(in, a, b, o);

    case TY_FN:
        if (a->n != b->n || a->aux != b->aux)
            return U_MISMATCH;
        {
            URes r = unify_kids(in, a, b, o);
            if (r != U_OK)
                return r;
        }
        return unify_elem(in, a, b, o);

    case TY_ADT:
        /* Two HirDefs describing the same declaration (same source node and
           name) are the same type. the resolver's predeclare/declare pass can hand out
           a second def for one item; enum_ty already treats those as one, and
           without the same rule here `Shape` fails to unify with `Shape`. */
        if (a->decl != b->decl)
            return U_MISMATCH;
        if (a->n != b->n || a->nrg != b->nrg || a->nct != b->nct)
            return U_MISMATCH;
        {
            URes cr = unify_consts(in, a->cargs, b->cargs, a->nct);
            if (cr != U_OK)
                return cr;
        }
        return unify_kids(in, a, b, o);    /* lifetime arguments ignored */

    case TY_DYN:
        if (a->decl != b->decl || a->aux != b->aux || a->n != b->n)
            return U_MISMATCH;
        return unify_kids(in, a, b, o);    /* lifetime argument ignored */

    case TY_PARAM:
        return a->decl == b->decl && a->idx == b->idx ? U_OK : U_MISMATCH;

    case TY_VAR:
    case TY_COUNT:
        break;
    }
    return U_MISMATCH;
}

bool infer_unify(Infer *in, const Type *a, const Type *b, InferOrigin o) {
    URes r;
    char as[192], bs[192];

    if (!in)
        return false;
    r = unify(in, a, b, o);
    if (r == U_OK)
        return true;
    if (r == U_REPORTED)
        return false;

    ty_str_buf(in->tc, ty_prune(a), as, sizeof as);
    ty_str_buf(in->tc, ty_prune(b), bs, sizeof bs);
    if (in->d) {
        if (o.what && *o.what)
            diag_add(in->d, SEV_ERROR, E_300, o.at,
                     "%s: type mismatch: cannot unify '%s' with '%s'", o.what, as, bs);
        else
            diag_add(in->d, SEV_ERROR, E_300, o.at,
                     "type mismatch: cannot unify '%s' with '%s'", as, bs);
    }
    return false;
}
