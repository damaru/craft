#include <string.h>

#include "sema/dynobj.h"
#include "sema/tc.h"

#include "base/codes.h"
#include "sema/collect.h"
#include "sema/gen_hir.h"

/* M4c C08: the strong `ty_ctor_dyn` hook (generics.md §5, Q135, Q154;
   Requirements 24 and 15).

   Elaborates the three trait-object constructors from HIR to `ty_dyn`:

     dyn_ref(a, R)              dyn_mut(a, R)
     dyn_own(R)                 dyn_own(R + Send + Sync + a)

   `a` is a lifetime (`_` elides it, `static` is the static lifetime); `R` is a
   requirement, optionally applied to its payload type `R(P)` (`P` is written
   only when the payload is named; the type still records it in `ty_dyn`'s
   arguments).  `dyn_own(R)` without a lifetime bound has the `static` region:
   a `dyn_own` payload holds no borrow unless a lifetime bound is written.

   Error codes: E300 for a malformed constructor application (wrong argument
   count, an argument that is not a lifetime, a second lifetime bound, an
   unknown `+` bound), E308 for a lifetime written where a type is needed, and
   E505 when `R` is not a requirement or is not object safe (dyn_object_safe's
   ObjWhy names the offending operation).  A written payload type is checked
   with `wf_note(..., WF_DYN)` and drained by `wf_drain` (Requirement 15,
   Q156), so the payload's `where` clause is the payload's own requirement,
   not the erased type's. */

enum { DYN_MAX_BOUNDS = 8, DYN_MAX_ARGS = 4 };

typedef struct DynSpec {
    HirTy *req;                               /* the requirement application */
    HirTy *bounds[DYN_MAX_BOUNDS];            /* extra `+ B` bounds */
    uint32_t nb;
    const Region *life;
    bool has_life;
} DynSpec;

static const char *sym_text(Tc *tc, Sym s) {
    return s && tc && tc->names ? tyctx_sym_str(tc->tctx, s) : "?";
}

/* `a` as a lifetime: HT_HOLE `_`, HT_LIFE (`static` has no def; a named
   lifetime may resolve to its declaration) or a DK_LPARAM name. */
static bool life_of(Tc *tc, const HirTy *a, const Region **out) {
    if (!a) {
        *out = region_elided(tc->tctx);
        return false;
    }
    if (a->kind == HT_HOLE) {
        *out = region_elided(tc->tctx);
        return true;
    }
    if (a->kind == HT_LIFE) {
        if (a->def && a->def->kind == DK_LPARAM)
            *out = region_named(tc->tctx, a->def->name,
                                ty_param_index(tc, a->def, DK_LPARAM));
        else
            *out = region_static(tc->tctx);
        return true;
    }
    if (a->kind == HT_NAME && a->def && a->def->kind == DK_LPARAM) {
        *out = region_named(tc->tctx, a->def->name,
                            ty_param_index(tc, a->def, DK_LPARAM));
        return true;
    }
    return false;
}

static bool is_life_ht(const HirTy *a) {
    return a && (a->kind == HT_HOLE || a->kind == HT_LIFE ||
                 (a->kind == HT_NAME && a->def && a->def->kind == DK_LPARAM));
}

/* One written argument of a dyn constructor: `R`, or the bound list
   `R + Send + Sync + a` (an HT_TUPLE of paths and lifetimes, built by
   hir_build_ty.c from NK_DYN_BOUND).  Returns false after reporting. */
static bool parse_spec(GenCtx *g, Tc *tc, HirTy *ht, HirTy *a, DynSpec *sp, bool allow_list) {
    uint32_t i;

    (void)g;
    sp->req = NULL;
    sp->nb = 0;
    sp->life = NULL;
    sp->has_life = false;
    if (!a)
        return false;
    if (a->kind == HT_ERR)
        return false;                          /* unresolved name: already reported */
    if (a->kind == HT_TUPLE && a->args.n) {
        if (!allow_list) {
            (void)tc_err(tc, ht->pos, E_300, "a bound list is written only on 'dyn_own'");
            return false;
        }
        for (i = 0; i < a->args.n; i++) {
            HirTy *b = a->args.v[i];

            if (!b || b->kind == HT_ERR)
                continue;
            if (is_life_ht(b)) {
                if (sp->has_life) {
                    (void)tc_err(tc, ht->pos, E_300,
                                 "a trait object takes at most one lifetime bound");
                    return false;
                }
                sp->life = NULL;
                if (!life_of(tc, b, &sp->life))
                    return false;
                sp->has_life = true;
                continue;
            }
            if (b->kind != HT_NAME || !b->def) {
                (void)tc_err(tc, ht->pos, E_300,
                             "a trait-object bound must be a requirement or a lifetime");
                return false;
            }
            if (b->def->kind != DK_REQ) {
                (void)tc_err(tc, ht->pos, E_505,
                             "`%s` is not a requirement; a trait object is built from a requirement",
                             sym_text(tc, b->def->name));
                return false;
            }
            if (!sp->req)
                sp->req = b;
            else if (sp->nb < DYN_MAX_BOUNDS)
                sp->bounds[sp->nb++] = b;
            else {
                (void)tc_err(tc, ht->pos, E_300, "too many bounds on a trait object");
                return false;
            }
        }
        if (!sp->req) {
            (void)tc_err(tc, ht->pos, E_300, "a trait object needs a requirement");
            return false;
        }
        return true;
    }
    if (a->kind == HT_NAME && a->def) {
        if (a->def->kind != DK_REQ) {
            (void)tc_err(tc, ht->pos, E_505,
                         "`%s` is not a requirement; a trait object is built from a requirement",
                         sym_text(tc, a->def->name));
            return false;
        }
        sp->req = a;
        return true;
    }
    if (a->kind == HT_NAME && !a->def && a->ast) {
        (void)tc_err(tc, ht->pos, E_505,
                     "not a requirement; a trait object is built from a requirement");
        return false;
    }
    (void)tc_err(tc, ht->pos, E_300,
                 "a trait object is built from a requirement (or a requirement bound list)");
    return false;
}

static const char *obj_why_text(ObjWhy why) {
    switch (why) {
    case OBJ_MULTI_PARAM_REQ: return "it must have exactly one type parameter";
    case OBJ_REQ_CONST_PARAM: return "it has a const parameter";
    case OBJ_OWN_PARAMS: return "the operation has its own type or const parameters";
    case OBJ_OWN_CONSTRAINT: return "the operation has a requirement constraint of its own";
    case OBJ_T_NOT_RECEIVER: return "a type parameter appears other than as the receiver";
    case OBJ_OK: break;
    }
    return "it is not object safe";
}

const Type *ty_ctor_dyn(void *self, Tc *tc, HirTy *t) {
    GenCtx *g = self;
    const char *name;
    DynKind kind;
    DynSpec sp;
    const Region *obj_life = NULL;
    HirTy *req = NULL;
    const char *rname = "?";
    Decl reqd;
    ReqId rid, bids[DYN_MAX_BOUNDS];
    uint32_t i, nb = 0, nargs = 0;
    const Type *args[DYN_MAX_ARGS];
    const Type *preq;
    DynBounds db;
    uint32_t bad = 0;
    ObjWhy why = OBJ_OK;

    if (!g || !tc || !tc->tctx || !t || !t->def)
        return NULL;
    name = sym_text(tc, t->def->name);
    if (strcmp(name, "dyn_ref") == 0)
        kind = DYN_REF;
    else if (strcmp(name, "dyn_mut") == 0)
        kind = DYN_MUT;
    else if (strcmp(name, "dyn_own") == 0)
        kind = DYN_OWN;
    else
        return tc_err(tc, t->pos, E_300, "unknown type constructor '%s'", name);

    memset(&sp, 0, sizeof sp);
    if (kind == DYN_REF || kind == DYN_MUT) {
        if (t->args.n != 2)
            return tc_err(tc, t->pos, E_300, "'%s' needs a lifetime and a requirement", name);
        if (!life_of(tc, t->args.v[0], &obj_life))
            return tc_err(tc, t->pos, E_308, "argument 1 of '%s' must be a lifetime", name);
        if (!parse_spec(g, tc, t, t->args.v[1], &sp, true))
            return ty_err(tc->tctx);
        if (sp.has_life) {
            (void)tc_err(tc, t->pos, E_300, "'%s' takes at most one lifetime bound", name);
            return ty_err(tc->tctx);
        }
        req = sp.req;
    } else {
        if (t->args.n != 1)
            return tc_err(tc, t->pos, E_300, "'dyn_own' needs a requirement or a bound list");
        if (!parse_spec(g, tc, t, t->args.v[0], &sp, true))
            return ty_err(tc->tctx);
        req = sp.req;
        obj_life = sp.has_life ? sp.life : region_static(tc->tctx);
    }
    if (!req || !req->def)
        return ty_err(tc->tctx);
    reqd = genh_decl(req->def);
    rname = sym_text(tc, req->def->name);

    rid = req_by_decl(g, genh_canon_def(reqd));
    if (!rid)
        rid = gen_collect_req(g, reqd);
    if (!rid)
        return tc_err(tc, t->pos, E_505, "`%s` is not a requirement", rname);
    if (!dyn_object_safe(g, rid, &bad, &why)) {
        const Req *q = req_get(g, rid);
        const char *opname = (q && bad < q->nops && q->ops[bad].name)
                                 ? sym_text(tc, q->ops[bad].name) : "?";

        if (why == OBJ_MULTI_PARAM_REQ || why == OBJ_REQ_CONST_PARAM)
            return tc_err(tc, t->pos, E_505,
                          "requirement `%s` is not object safe: %s", rname, obj_why_text(why));
        return tc_err(tc, t->pos, E_505,
                      "requirement `%s` is not object safe: operation `%s`: %s",
                      rname, opname, obj_why_text(why));
    }

    /* The extra `+ B` bounds: Send and Sync set the DB_* bits; anything else
       is not a trait-object bound (spec §5: `R + Send + Sync + a`). */
    for (i = 0; i < sp.nb; i++) {
        HirTy *b = sp.bounds[i];
        ReqId br = req_by_decl(g, genh_canon_def(genh_decl(b->def)));

        if (!br)
            br = gen_collect_req(g, genh_decl(b->def));
        if (!br)
            return tc_err(tc, t->pos, E_505, "`%s` is not a requirement",
                          sym_text(tc, b->def->name));
        if (req_prelude_of(g, br) != PR_SEND && req_prelude_of(g, br) != PR_SYNC)
            return tc_err(tc, t->pos, E_300,
                          "`%s` is not a trait-object bound; write Send, Sync or a lifetime",
                          sym_text(tc, b->def->name));
        if (nb < DYN_MAX_BOUNDS)
            bids[nb++] = br;
    }
    db = dyn_parse_bounds(g, bids, nb, sp.has_life ? sp.life : NULL);

    /* The written payload argument `R(P)`, when present. */
    if (req->args.n > 1)
        return tc_err(tc, t->pos, E_300,
                      "requirement `%s` takes one type argument", rname);
    for (i = 0; i < req->args.n; i++) {
        HirTy *pa = req->args.v[i];
        const Type *pt;

        if (!pa)
            continue;
        pt = ty_elab(tc, pa, TYOF_LOCAL);
        if (!pt || (pt->flags & TF_HAS_ERR))
            return ty_err(tc->tctx);
        if (nargs < DYN_MAX_ARGS)
            args[nargs++] = pt;
        /* Requirement 15 / Q156: the payload is a written type and is well
           formed; the note is drained by wf_drain (WF_DYN).  check_wf.c's
           walk_type does not re-walk a TY_DYN's payload, so it is reported
           once. */
        wf_note(g, gen_env(g), pt, t->pos, WF_DYN);
    }
    preq = ty_dyn(tc->tctx, kind, reqd, nargs ? args : NULL, nargs, obj_life, db.bits);
    return preq;
}
