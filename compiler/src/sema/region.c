#include "sema/types.h"

#include <string.h>

#include "map.h"
#include "sema/tyintern.h"

const Region *tyintern_region(TyIntern *ti, const Region *probe) {
    const Region *hit = map_get(ti->regions, probe);
    Region *r;

    if (hit)
        return hit;
    r = arena_alloc(ti->arena, sizeof *r);
    *r = *probe;
    map_put(ti->regions, r, r);
    return r;
}

const ConstTerm *tyintern_const(TyIntern *ti, const ConstTerm *probe) {
    const ConstTerm *hit = map_get(ti->consts, probe);
    ConstTerm *c;

    if (hit)
        return hit;
    c = arena_alloc(ti->arena, sizeof *c);
    *c = *probe;
    map_put(ti->consts, c, c);
    return c;
}

const Region *region_static(TyCtx *tc) {
    Region r = { .k = RG_STATIC };
    return tyintern_region(tyctx_intern(tc), &r);
}

const Region *region_elided(TyCtx *tc) { return &tyctx_intern(tc)->elided; }

const Region *region_named(TyCtx *tc, Sym name, uint32_t idx) {
    Region r = { .k = RG_NAMED, .name = name, .idx = idx };
    return tyintern_region(tyctx_intern(tc), &r);
}

const ConstTerm *cterm_val(TyCtx *tc, uint64_t v) {
    ConstTerm c = { .k = CONST_VAL, .val = v };
    return tyintern_const(tyctx_intern(tc), &c);
}

const ConstTerm *cterm_param(TyCtx *tc, const void *decl, uint32_t idx) {
    ConstTerm c = { .k = CONST_PARAM, .decl = decl, .idx = idx };
    return tyintern_const(tyctx_intern(tc), &c);
}

const ConstTerm *cterm_neutral(TyCtx *tc, uint64_t nf_hash) {
    ConstTerm c = { .k = CONST_NEUTRAL, .nf_hash = nf_hash };
    return tyintern_const(tyctx_intern(tc), &c);
}


/* ---- const inference variables (Q205) ---- */

const ConstTerm *cterm_var(TyCtx *tc) {
    TyIntern *ti = tyctx_intern(tc);
    ConstTerm *c = arena_alloc(ti->arena, sizeof *c);

    memset(c, 0, sizeof *c);
    c->k = CONST_VAR;
    c->val = ti->next_cvar_id++;
    return c;
}

const ConstTerm *cterm_prune(const TyCtx *tc, const ConstTerm *t) {
    TyCtx *m = (TyCtx *)tc;
    TyIntern *ti;
    int guard = 0;

    if (!t || !tc)
        return t;
    ti = tyctx_intern(m);
    while (t && t->k == CONST_VAR && guard++ < 64) {
        const ConstTerm *next = map_get(ti->cvars, t);

        if (!next || next == t)
            break;
        t = next;
    }
    return t;
}

bool cterm_bind(TyCtx *tc, const ConstTerm *var, const ConstTerm *to) {
    TyIntern *ti;
    const ConstTerm *cur;

    if (!tc || !var || var->k != CONST_VAR || !to)
        return false;
    ti = tyctx_intern(tc);
    to = cterm_prune(tc, to);
    if (to == var)
        return true;
    if (to && to->k == CONST_VAR) {
        /* two variables: point one at the other */
        map_put(ti->cvars, var, (void *)(uintptr_t)to);
        return true;
    }
    cur = cterm_prune(tc, var);
    if (cur != var) {
        /* already bound */
        if (cur == to)
            return true;
        if (cur && cur->k == CONST_VAL && to && to->k == CONST_VAL)
            return cur->val == to->val;
        if (cur && to && cur->k == CONST_PARAM && to->k == CONST_PARAM)
            return cur->decl == to->decl && cur->idx == to->idx;
        return cur == to;
    }
    map_put(ti->cvars, var, (void *)(uintptr_t)to);
    return true;
}
