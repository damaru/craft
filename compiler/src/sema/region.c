#include "sema/types.h"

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
