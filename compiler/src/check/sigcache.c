/* M5c c14: signature cache and call-site instantiation
 * (spec/borrow-checker.md §10.6; Q76; compiler/docs/sir.md "Region
 * inference" design item 4).
 *
 * `sig_of(CheckCx*, HirId decl)` returns the elided `SirSig` of a callable
 * declaration, cached in `CheckCx.sigs`.  The declaration is looked up by its
 * M1 AST NodeId through the HIR units and member scopes; a failed lookup or
 * an elision failure is cached as a negative entry so one E010 is emitted
 * per declaration.
 *
 * `sig_instantiate` allocates a fresh contiguous block of region variables
 * for:
 *   - every lifetime parameter of the signature (`nlife`, declared and
 *     elided alike), in signature order;
 *   - every region slot of every concrete type argument (`SirCallee.targs`),
 *     in argument and canonical slot order.  A type argument whose type has
 *     no slots expands `SG_TPARAM` to no slots; a referenced type parameter
 *     with no supplied type argument gets one fallback variable.
 * It then maps each parameter and result slot through `SG_STATIC`,
 * `SG_LIFE` and `SG_TPARAM` (the last expands to that type argument's
 * variables, shared by every occurrence in parameters and result) and maps
 * the declared and implied bounds to the fresh lifetime variables. */

#include <stdlib.h>
#include <string.h>

#include "check/check.h"
#include "check/region.h"
#include "check/sig.h"
#include "check/regvars.h"
#include "check/sigcache.h"

#include "sema/generics.h"
#include "sema/hir.h"
#include "sema/reqs.h"
#include "sema/sema.h"
#include "sir/sir.h"
#include "sir/tyview.h"
#include "syntax/ast.h"

/* ---- HIR declaration lookup and the signature cache ---- */

static const struct HirDef *def_in_def(const HirDef *d, HirId decl);

static const struct HirDef *def_in_list(const HirDefs *ds, HirId decl) {
    uint32_t i;

    if (!ds || !ds->v)
        return NULL;
    for (i = 0; i < ds->n; i++) {
        const HirDef *hit = def_in_def(ds->v[i], decl);

        if (hit)
            return hit;
    }
    return NULL;
}

static const struct HirDef *def_in_scope(const HirScope *sc, HirId decl) {
    uint32_t i;

    if (!sc || !sc->v)
        return NULL;
    for (i = 0; i < sc->n; i++) {
        const HirDef *hit = def_in_def(sc->v[i], decl);

        if (hit)
            return hit;
    }
    return NULL;
}

static const struct HirDef *def_in_def(const HirDef *d, HirId decl) {
    const struct HirDef *hit = NULL;

    if (!d)
        return NULL;
    if (d->ast && (HirId)d->ast->id == decl)
        return d;
    switch (d->kind) {
    case DK_STRUCT:
    case DK_UNION:
        hit = def_in_scope(d->as.agg.members, decl);
        break;
    case DK_ENUM:
        hit = def_in_scope(d->as.en.members, decl);
        break;
    case DK_REQ:
        hit = def_in_list(&d->as.req.ops, decl);
        break;
    case DK_SATISFY:
        hit = def_in_list(&d->as.sat.ops, decl);
        break;
    default:
        break;
    }
    return hit;
}

static const struct HirDef *find_decl_def(const struct Sema *sema, HirId decl) {
    uint32_t i;
    const struct HirDef *hit;

    if (!sema || decl == SIR_NONE || decl == 0)
        return NULL;
    if (sema->units) {
        for (i = 0; i < sema->nunits; i++) {
            const HirUnit *u = sema->units[i];

            if (!u)
                continue;
            hit = def_in_list(&u->items, decl);
            if (hit)
                return hit;
            hit = def_in_list(&u->hidden, decl);
            if (hit)
                return hit;
        }
    }
    if (sema->mods) {
        for (i = 0; i < sema->nmods; i++) {
            const struct Module *m = sema->mods[i];
            const HirUnit *u = m ? m->unit : NULL;

            if (!u)
                continue;
            hit = def_in_list(&u->items, decl);
            if (hit)
                return hit;
            hit = def_in_list(&u->hidden, decl);
            if (hit)
                return hit;
        }
    }
    hit = def_in_scope(sema->prelude, decl);
    return hit;
}

static char sig_neg_marker;

const SirSig *sig_of(CheckCx *cx, HirId decl) {
    void *slot;
    const struct HirDef *def;
    SirSig *sig;

    if (!cx || decl == SIR_NONE || decl == 0)
        return NULL;
    if (!cx->sigs)
        cx->sigs = map_new_ptr();
    if (!cx->sigs)
        return NULL;
    slot = map_get(cx->sigs, MAP_KEY(decl));
    if (slot == &sig_neg_marker)
        return NULL;
    if (slot)
        return (const SirSig *)slot;
    def = find_decl_def(cx->sema, decl);
    if (!def) {
        map_put(cx->sigs, MAP_KEY(decl), &sig_neg_marker);
        return NULL;
    }
    sig = sig_elide(cx, def, cx->diags);
    if (!sig) {
        map_put(cx->sigs, MAP_KEY(decl), &sig_neg_marker);
        return NULL;
    }
    map_put(cx->sigs, MAP_KEY(decl), sig);
    return sig;
}

/* ---- instantiation helpers ---- */

static Arena *inst_arena(const RegionCx *rcx, const CheckCx *cx) {
    if (rcx && rcx->body && rcx->body->arena)
        return rcx->body->arena;
    if (cx && cx->sema && cx->sema->arena)
        return cx->sema->arena;
    if (cx && cx->s && cx->s->arena)
        return cx->s->arena;
    return NULL;
}

static void *inst_alloc(const RegionCx *rcx, const CheckCx *cx, size_t n,
                        size_t esz) {
    Arena *a = inst_arena(rcx, cx);

    if (n == 0)
        return NULL;
    if (!a)
        return NULL;
    if (n > SIZE_MAX / esz)
        base_alloc_too_large("signature instantiation");
    return arena_alloc(a, n * esz);
}

/* Number of region slots of a type, tolerating both truncating and
 * total-count TyView.slots callbacks (same rule as regvars.c). */
static uint32_t tv_slot_count(const TyView *tv, SirTy ty) {
    uint32_t cap = 8;
    SirSlot *buf;
    uint32_t n;

    if (!tv || !tv->slots || !ty)
        return 0;
    buf = (SirSlot *)xmalloc((size_t)cap * sizeof *buf);
    for (;;) {
        n = tv->slots(tv->cx, ty, buf, cap);
        if (n < cap) {
            free(buf);
            return n;
        }
        if (cap > (1u << 29)) {
            free(buf);
            return n;
        }
        {
            uint32_t next = n > cap ? n : cap * 2u;

            if (next <= cap || next > (1u << 30))
                next = cap + 1u;
            if (next == cap || next > (1u << 30)) {
                free(buf);
                return n;
            }
            cap = next;
            buf = (SirSlot *)base_realloc_n(buf, cap, sizeof *buf,
                                            "signature slot buffer");
        }
    }
}

static uint32_t max_tparam(const SirSig *sig) {
    uint32_t i, j, m = 0;

    for (i = 0; i < sig->nparam; i++) {
        const SigSlots *ps = sig->pslots ? &sig->pslots[i] : NULL;

        for (j = 0; ps && ps->s && j < ps->n; j++)
            if (ps->s[j].kind == SG_TPARAM && ps->s[j].idx + 1u > m)
                m = ps->s[j].idx + 1u;
    }
    for (j = 0; sig->rslots.s && j < sig->rslots.n; j++)
        if (sig->rslots.s[j].kind == SG_TPARAM &&
            sig->rslots.s[j].idx + 1u > m)
            m = sig->rslots.s[j].idx + 1u;
    return m;
}

static uint32_t slots_var_count(const SigSlots *sl, const CallInst *ci) {
    uint32_t j, n = 0;

    if (!sl || !sl->s)
        return 0;
    for (j = 0; j < sl->n; j++) {
        const SigSlot *s = &sl->s[j];

        if (s->kind == SG_TPARAM && s->idx < ci->ntarg)
            n += ci->targ_nslots[s->idx];
        else
            n++;
    }
    return n;
}

static void slots_emit(const SigSlots *sl, const CallInst *ci, RVar *out,
                       uint32_t *pos) {
    uint32_t j, w = *pos;

    if (!sl || !sl->s) {
        *pos = w;
        return;
    }
    for (j = 0; j < sl->n; j++) {
        const SigSlot *s = &sl->s[j];

        switch (s->kind) {
        case SG_STATIC:
            out[w++] = 0;
            break;
        case SG_LIFE:
            out[w++] = (s->idx < ci->nlife && ci->life) ? ci->life[s->idx] : 0;
            break;
        case SG_TPARAM:
            if (s->idx < ci->ntarg && ci->targ_var) {
                uint32_t k, off = ci->targ_slot0[s->idx];

                for (k = 0; k < ci->targ_nslots[s->idx]; k++)
                    out[w++] = ci->targ_var[off + k];
            }
            break;
        default:
            out[w++] = 0;
            break;
        }
    }
    *pos = w;
}

/* A requirement operation lowered as a direct call carries the AST NodeId of
 * its operation declaration; source units keep requirement operations in the
 * M4 Req table (HirDef.as.req.ops is filled only for imported interfaces), so
 * that NodeId is not found by the unit-scope lookup `sig_of` performs.  Find
 * the operation's HIR definition through the requirement table instead. */
static const struct HirDef *req_op_def_of_decl(CheckCx *cx, HirId decl) {
    GenCtx *g = cx ? cx->gen : NULL;
    uint32_t n, i, j;

    if (!g || decl == SIR_NONE || decl == 0)
        return NULL;
    n = req_count(g);
    for (i = 1; i <= n; i++) {
        const Req *r = req_get(g, (ReqId)i);

        if (!r)
            continue;
        for (j = 0; j < r->nops; j++) {
            const struct HirDef *d = (const struct HirDef *)r->ops[j].def;

            if (d && d->ast && (HirId)d->ast->id == decl)
                return d;
        }
    }
    return NULL;
}

static const SirSig *elide_def_quiet(CheckCx *cx, const struct HirDef *def) {
    Diags *sink = diags_new(NULL);
    CheckCx tmp = *cx;
    const SirSig *r;

    tmp.diags = sink;
    r = sig_elide(&tmp, def, sink);
    diags_free(sink);
    return r;
}

static const SirSig *callee_sig(CheckCx *cx, const SirCallee *cal) {
    const SirSig *s;

    if (!cal)
        return NULL;
    if (cal->sig)
        return cal->sig;
    if (cal->decl != SIR_NONE) {
        s = sig_of(cx, cal->decl);      /* cached, including a cached failure */
        if (s)
            return s;
    }
    if (cal->def) {
        /* A declaration carried by the SIR but not found through the unit
         * tables (for example a method of a test stub imported by `include`)
         * still has its HIR definition; elide it into a private sink so the
         * region pass never adds diagnostics here. */
        return elide_def_quiet(cx, cal->def);
    }
    {
        const struct HirDef *op = req_op_def_of_decl(cx, cal->decl);

        if (op)
            return elide_def_quiet(cx, op);
    }
    return NULL;
}

bool sig_instantiate(CheckCx *cx, RegionCx *rcx, const SirCallee *cal,
                     struct CallInst *out) {
    const SirSig *sig;
    const TyView *tv;
    CallInst ci;
    uint32_t i, cur, total_targs = 0, total = 0, nparam_slots = 0;
    uint32_t nret_slots = 0, ntarg, base;
    uint64_t total64;

    if (!rcx || !cal || !out)
        return false;
    memset(out, 0, sizeof *out);
    memset(&ci, 0, sizeof ci);
    sig = callee_sig(cx, cal);
    if (!sig)
        return false;
    tv = rcx->body ? rcx->body->tv : NULL;
    ci.decl = cal->decl;
    ci.sig = sig;
    ci.targs = cal->targs;
    ci.ntargs = cal->ntargs;

    /* Type-argument slot tables.  A referenced type parameter with no
       supplied type argument gets one fallback slot variable. */
    ntarg = cal->ntargs;
    {
        uint32_t need = max_tparam(sig);

        if (need > ntarg)
            ntarg = need;
    }
    ci.ntarg = ntarg;
    if (ntarg) {
        ci.targ_slot0 = (uint32_t *)inst_alloc(rcx, cx, ntarg,
                                               sizeof *ci.targ_slot0);
        ci.targ_nslots = (uint32_t *)inst_alloc(rcx, cx, ntarg,
                                                sizeof *ci.targ_nslots);
        if (!ci.targ_slot0 || !ci.targ_nslots)
            return false;
        for (i = 0; i < ntarg; i++) {
            uint32_t n = 0;

            if (i < cal->ntargs && cal->targs && cal->targs[i] && tv)
                n = tv_slot_count(tv, cal->targs[i]);
            else if (i >= cal->ntargs)
                n = 1;
            ci.targ_slot0[i] = total_targs;
            ci.targ_nslots[i] = n;
            if ((uint64_t)total_targs + n > (uint64_t)UINT32_MAX)
                return false;
            total_targs += n;
        }
    }
    total64 = (uint64_t)sig->nlife + total_targs;
    if (total64 > (uint64_t)UINT32_MAX)
        return false;
    total = (uint32_t)total64;
    base = regions_new_vars(rcx, total);
    if (base == SIR_NONE)
        return false;
    ci.var0 = base;
    ci.nvars = total;
    cur = base;

    ci.nlife = sig->nlife;
    if (ci.nlife) {
        ci.life = (RVar *)inst_alloc(rcx, cx, ci.nlife, sizeof *ci.life);
        if (!ci.life)
            return false;
        for (i = 0; i < ci.nlife; i++)
            ci.life[i] = cur++;
    }
    if (total_targs) {
        ci.targ_var = (RVar *)inst_alloc(rcx, cx, total_targs,
                                         sizeof *ci.targ_var);
        if (!ci.targ_var)
            return false;
        for (i = 0; i < total_targs; i++)
            ci.targ_var[i] = cur++;
    }

    ci.nparam = sig->nparam;
    if (ci.nparam) {
        ci.param_slot0 = (uint32_t *)inst_alloc(rcx, cx, ci.nparam,
                                                sizeof *ci.param_slot0);
        ci.param_nslots = (uint32_t *)inst_alloc(rcx, cx, ci.nparam,
                                                 sizeof *ci.param_nslots);
        if (!ci.param_slot0 || !ci.param_nslots)
            return false;
        for (i = 0; i < ci.nparam; i++) {
            uint32_t n = slots_var_count(sig->pslots ? &sig->pslots[i] : NULL,
                                         &ci);

            ci.param_slot0[i] = nparam_slots;
            ci.param_nslots[i] = n;
            if ((uint64_t)nparam_slots + n > (uint64_t)UINT32_MAX)
                return false;
            nparam_slots += n;
        }
        if (nparam_slots) {
            uint32_t pos = 0;

            ci.param_var = (RVar *)inst_alloc(rcx, cx, nparam_slots,
                                              sizeof *ci.param_var);
            if (!ci.param_var)
                return false;
            for (i = 0; i < ci.nparam; i++) {
                slots_emit(sig->pslots ? &sig->pslots[i] : NULL, &ci,
                           ci.param_var, &pos);
            }
            ci.nparam_slots = pos;
        }
    }
    nret_slots = slots_var_count(&sig->rslots, &ci);
    ci.nret_slots = nret_slots;
    if (nret_slots) {
        uint32_t pos = 0;

        ci.ret_var = (RVar *)inst_alloc(rcx, cx, nret_slots,
                                        sizeof *ci.ret_var);
        if (!ci.ret_var)
            return false;
        slots_emit(&sig->rslots, &ci, ci.ret_var, &pos);
        ci.nret_slots = pos;
    }

    if (sig->nbound) {
        ci.nbound = sig->nbound;
        ci.bound_longer = (RVar *)inst_alloc(rcx, cx, ci.nbound,
                                             sizeof *ci.bound_longer);
        ci.bound_shorter = (RVar *)inst_alloc(rcx, cx, ci.nbound,
                                              sizeof *ci.bound_shorter);
        if (!ci.bound_longer || !ci.bound_shorter)
            return false;
        for (i = 0; i < ci.nbound; i++) {
            uint32_t lo = sig->bound[i].longer, sh = sig->bound[i].shorter;

            ci.bound_longer[i] = lo < ci.nlife ? ci.life[lo] : 0;
            ci.bound_shorter[i] = sh < ci.nlife ? ci.life[sh] : 0;
        }
    }
    if (sig->nimplied) {
        ci.nimplied = sig->nimplied;
        ci.implied_longer = (RVar *)inst_alloc(rcx, cx, ci.nimplied,
                                               sizeof *ci.implied_longer);
        ci.implied_shorter = (RVar *)inst_alloc(rcx, cx, ci.nimplied,
                                                sizeof *ci.implied_shorter);
        if (!ci.implied_longer || !ci.implied_shorter)
            return false;
        for (i = 0; i < ci.nimplied; i++) {
            uint32_t lo = sig->implied[i].longer, sh = sig->implied[i].shorter;

            ci.implied_longer[i] = lo < ci.nlife ? ci.life[lo] : 0;
            ci.implied_shorter[i] = sh < ci.nlife ? ci.life[sh] : 0;
        }
    }
    *out = ci;
    return true;
}
