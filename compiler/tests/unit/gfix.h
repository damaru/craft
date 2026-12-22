#ifndef SC_TEST_GFIX_H
#define SC_TEST_GFIX_H

/* M4a A04: the fixture the requirement-core unit tests build on.

   It wraps M3's `TyFix` (tests/unit/tyfix.h: a TyCtx with a fake TyHost, a
   stub WellKnown and the common types) and adds what M4 needs beyond the type
   context: units, declarations with a class and an owning unit, requirements,
   satisfactions, and a fake `GenHost` whose six callbacks answer from those
   little tables.

   Declarations are identified by their address, like tyfix.h: a `Decl` is the
   address of a fixture-owned record.  The prelude names come from
   `fx_wk`: one fake declaration per PreludeReq, so `req_bind_known` exercises
   the real path through `GenHost.wk` and `fx_wk_unset` can leave one unbound.

   Everything is `static inline`; `fx_new`/`fx_free` own the storage.

   Typical use:

       Fx fx; fx_new(&fx);
       FxUnit *u = fx_unit(&fx, "user.craft");
       Decl vec = fx_adt(&fx, "Vec", u, 1);
       const Type *vi = fx_ty(&fx, vec, fx_prim(&fx, P_I32));
       ReqId r = fx_req(&fx, "Show", u, 1, 0);
       fx_sat0(&fx, r, u, &vi, 1);
       ...
       fx_free(&fx);
*/

#include <stdarg.h>
#include <string.h>

#include "harness.h"
#include "sema/reqs.h"
#include "tyfix.h"

typedef struct FxUnit {
    Sym name;
    bool prelude;
    struct FxUnit **imports; uint32_t nimp, capimp;
} FxUnit;

typedef struct FxDecl {
    Decl decl;                             /* the handle a Decl is */
    FxUnit *unit;
    DefClass cls;
    Sym name;
    uint32_t nparams;
} FxDecl;

/* One `where` entry of a satisfaction or requirement, in fixture terms. */
typedef struct FxWhere { ReqId req; const Type *const *args; uint32_t n; } FxWhere;

typedef struct Fx {
    TyFix tf;                              /* first: the typer fixture */
    Arena *ar;                             /* == tf.arena */
    GenCtx *g;
    GenHost host;
    FxUnit **units; uint32_t nunits, capunits;
    FxDecl **decls; uint32_t ndecls, capdecls;
    Decl prelude_decl[PR__COUNT];          /* what fx_wk answers */
    FxUnit *prelude_unit;
} Fx;

/* ---- small helpers ---- */

static inline void *fx_alloc(Fx *f, size_t n) {
    return arena_alloc(f->ar, n);
}

static inline const Type *fx_prim(Fx *f, PrimKind k) {
    return f->tf.prim[k];
}

static inline const Type *fx_param(Fx *f, Decl owner, uint32_t idx) {
    return ty_param(f->tf.tc, owner, idx);
}

static inline const Type *fx_ty0(Fx *f, Decl adt) {
    return ty_adt(f->tf.tc, adt, NULL, 0, NULL, 0, NULL, 0);
}

static inline const Type *fx_adt_ty(Fx *f, Decl adt, const Type *const *args, uint32_t n) {
    return ty_adt(f->tf.tc, adt, args, n, NULL, 0, NULL, 0);
}

/* `nparams` type arguments, then NULL. */
static inline const Type *fx_ty(Fx *f, Decl adt, ...) {
    const Type *args[TYFIX_MAX_PARAMS];
    uint32_t n = 0, i;
    va_list ap;

    for (i = 0; i < f->ndecls; i++)
        if (f->decls[i]->decl == adt) {
            n = f->decls[i]->nparams;
            break;
        }
    if (i == f->ndecls) {                  /* a bare tyfix declaration */
        TyFixDecl *td = tyfix_find(&f->tf, adt);

        n = td ? td->nparams : 0;
    }
    if (n > TYFIX_MAX_PARAMS)
        n = TYFIX_MAX_PARAMS;
    va_start(ap, adt);
    for (i = 0; i < n; i++)
        args[i] = va_arg(ap, const Type *);
    va_end(ap);
    return fx_adt_ty(f, adt, args, n);
}

static inline const Type *fx_ty_life(Fx *f, Decl adt, const Region *rg, ...) {
    const Type *args[TYFIX_MAX_PARAMS];
    const Region *rgs[TYFIX_MAX_PARAMS];
    uint32_t n = 0, i;
    va_list ap;

    for (i = 0; i < f->ndecls; i++)
        if (f->decls[i]->decl == adt) {
            n = f->decls[i]->nparams;
            break;
        }
    if (i == f->ndecls) {
        TyFixDecl *td = tyfix_find(&f->tf, adt);

        n = td ? td->nparams : 0;
    }
    if (n > TYFIX_MAX_PARAMS)
        n = TYFIX_MAX_PARAMS;
    va_start(ap, rg);
    for (i = 0; i < n; i++)
        args[i] = va_arg(ap, const Type *);
    va_end(ap);
    for (i = 0; i < n; i++)
        rgs[i] = rg;
    return ty_adt(f->tf.tc, adt, args, n, rgs, n, NULL, 0);
}

static inline const Type *fx_ref(Fx *f, const Type *t) {
    return ty_ref(f->tf.tc, region_elided(f->tf.tc), t);
}

static inline const Type *fx_ref_r(Fx *f, const Region *rg, const Type *t) {
    return ty_ref(f->tf.tc, rg, t);
}

static inline const Type *fx_mut(Fx *f, const Type *t) {
    return ty_mut(f->tf.tc, region_elided(f->tf.tc), t);
}

static inline const Type *fx_mut_r(Fx *f, const Region *rg, const Type *t) {
    return ty_mut(f->tf.tc, rg, t);
}

static inline const Type *fx_own(Fx *f, const Type *t) {
    return ty_own(f->tf.tc, t);
}

static inline const Type *fx_gc(Fx *f, const Type *t) {
    return ty_gc(f->tf.tc, t);
}

static inline const Type *fx_slice(Fx *f, const Type *t, bool is_mut) {
    return ty_slice(f->tf.tc, region_elided(f->tf.tc), t, is_mut);
}

static inline const Type *fx_ptr(Fx *f, const Type *t) {
    return ty_ptr(f->tf.tc, t);
}

static inline const Type *fx_array(Fx *f, const Type *t, uint64_t n) {
    return ty_array(f->tf.tc, t, cterm_val(f->tf.tc, n));
}

static inline const Type *fx_tuple(Fx *f, ...) {
    const Type *elems[8];
    uint32_t n = 0;
    va_list ap;

    va_start(ap, f);
    while (n < 8) {
        const Type *t = va_arg(ap, const Type *);

        if (!t)
            break;
        elems[n++] = t;
    }
    va_end(ap);
    return ty_tuple(f->tf.tc, elems, n);
}

/* "Vec(i32)" etc., for CHECK_EQ_STR. */
static inline void fx_show(Fx *f, const Type *t, char *buf, size_t n) {
    ty_str_buf(f->tf.tc, t, buf, n);
}

static inline uint32_t fx_errors(Fx *f) {
    return (uint32_t)diags_count(f->tf.diags, SEV_ERROR);
}

/* ---- units ---- */

static inline FxUnit *fx_unit(Fx *f, const char *name) {
    uint32_t i;
    FxUnit *u;

    for (i = 0; i < f->nunits; i++)
        if (strcmp(tyctx_sym_str(f->tf.tc, f->units[i]->name), name) == 0)
            return f->units[i];
    if (f->nunits == f->capunits) {
        uint32_t cap = f->capunits ? f->capunits * 2u : 8u;
        FxUnit **nv = fx_alloc(f, (size_t)cap * sizeof *nv);

        for (i = 0; i < f->nunits; i++)
            nv[i] = f->units[i];
        f->units = nv;
        f->capunits = cap;
    }
    u = fx_alloc(f, sizeof *u);
    u->name = intern(f->tf.names, name, strlen(name));
    f->units[f->nunits++] = u;
    return u;
}

static inline void fx_unit_prelude(Fx *f, FxUnit *u) {
    (void)f;
    u->prelude = true;
}

static inline void fx_imports(Fx *f, FxUnit *from, FxUnit *to) {
    uint32_t i;

    for (i = 0; i < from->nimp; i++)
        if (from->imports[i] == to)
            return;
    if (from->nimp == from->capimp) {
        uint32_t cap = from->capimp ? from->capimp * 2u : 4u;
        FxUnit **nv = fx_alloc(f, (size_t)cap * sizeof *nv);

        for (i = 0; i < from->nimp; i++)
            nv[i] = from->imports[i];
        from->imports = nv;
        from->capimp = cap;
    }
    from->imports[from->nimp++] = to;
}

/* ---- declarations ---- */

static inline Decl fx_decl(Fx *f, const char *name, FxUnit *u, DefClass cls, uint32_t nparams) {
    FxDecl *d;
    TyFixDecl *td;
    uint32_t i;

    if (f->ndecls == f->capdecls) {
        uint32_t cap = f->capdecls ? f->capdecls * 2u : 16u;
        FxDecl **nv = fx_alloc(f, (size_t)cap * sizeof *nv);

        for (i = 0; i < f->ndecls; i++)
            nv[i] = f->decls[i];
        f->decls = nv;
        f->capdecls = cap;
    }
    td = tyfix_decl(&f->tf, name, cls == DC_ADT ? ADF_STRUCT : ADF_OPAQUE);
    d = fx_alloc(f, sizeof *d);
    d->decl = td;
    d->unit = u;
    d->cls = cls;
    d->name = td->name;
    d->nparams = nparams;
    f->decls[f->ndecls++] = d;
    for (i = 0; i < nparams && i < TYFIX_MAX_PARAMS; i++) {
        char buf[16];

        snprintf(buf, sizeof buf, "T%u", i);
        tyfix_param(&f->tf, td, i, buf);
    }
    return td;
}

/* A struct/enum declaration of `nparams` type parameters. */
static inline Decl fx_adt(Fx *f, const char *name, FxUnit *u, uint32_t nparams) {
    return fx_decl(f, name, u, DC_ADT, nparams);
}

static inline FxDecl *fx_decl_info(Fx *f, Decl d) {
    uint32_t i;

    for (i = 0; i < f->ndecls; i++)
        if (f->decls[i]->decl == d)
            return f->decls[i];
    return NULL;
}

/* ---- GenHost callbacks ---- */

static inline Unit fx_host_decl_unit(void *ud, Decl d) {
    Fx *f = ud;
    FxDecl *info = fx_decl_info(f, d);

    return info ? (Unit)info->unit : NULL;
}

static inline DefClass fx_host_decl_class(void *ud, Decl d) {
    Fx *f = ud;
    FxDecl *info = fx_decl_info(f, d);

    return info ? info->cls : DC_OTHER;
}

static inline Sym fx_host_decl_name(void *ud, Decl d) {
    Fx *f = ud;
    FxDecl *info = fx_decl_info(f, d);

    return info ? info->name : 0;
}

static inline bool fx_host_unit_is_prelude(void *ud, Unit u) {
    (void)ud;
    return u && ((FxUnit *)u)->prelude;
}

static inline FxUnit *fx_imports_find(FxUnit *from, FxUnit *to, int depth) {
    uint32_t i;

    if (from == to)
        return from;
    if (depth > 32)
        return NULL;
    for (i = 0; i < from->nimp; i++)
        if (fx_imports_find(from->imports[i], to, depth + 1))
            return from->imports[i];
    return NULL;
}

static inline bool fx_host_unit_imports(void *ud, Unit from, Unit to) {
    (void)ud;
    if (!from || !to)
        return false;
    return from == to || fx_imports_find((FxUnit *)from, (FxUnit *)to, 0) != NULL;
}

static inline Sym fx_host_unit_name(void *ud, Unit u) {
    (void)ud;
    return u ? ((FxUnit *)u)->name : 0;
}

/* The single source of prelude names, as M2's wk_get is for the driver. */
static inline Decl fx_wk(void *ud, uint32_t k) {
    Fx *f = ud;

    if (k >= (uint32_t)PR__COUNT)
        return NULL;
    return f->prelude_decl[k];
}

static inline void fx_wk_set(Fx *f, PreludeReq k, Decl d) {
    f->prelude_decl[k] = d;
}

/* Makes a PreludeReq unbound, to test a prelude the fixture does not know. */
static inline void fx_wk_unset(Fx *f, PreludeReq k) {
    f->prelude_decl[k] = NULL;
}

/* The declaration fx_wk returns for a PreludeReq, to hand to fx_req_decl. */
static inline Decl fx_wk_decl(Fx *f, PreludeReq k) {
    return fx_wk(f, (uint32_t)k);
}

/* ---- requirements ---- */

/* Adds an operation to a registered requirement (the requirement itself is
   immutable once req_add copied it, so the copy in the registry grows). */
static inline void fx_req_add_op(Fx *f, ReqId id, const char *name, const Type *sig) {
    Req *r = (Req *)req_get(f->g, id);
    ReqOp *ops;
    uint32_t i;

    if (!r)
        return;
    ops = fx_alloc(f, (size_t)(r->nops + 1) * sizeof *ops);
    for (i = 0; i < r->nops; i++)
        ops[i] = r->ops[i];
    memset(&ops[r->nops], 0, sizeof ops[0]);
    ops[r->nops].name = intern(f->tf.names, name, strlen(name));
    ops[r->nops].sig = sig;
    ops[r->nops].self = SELF_NONE;
    ops[r->nops].at = f->tf.at;
    r->ops = ops;
    r->nops++;
}


/* A Req record bound to a declaration the caller already made (the wk one). */
static inline ReqId fx_req_decl(Fx *f, Decl decl, FxUnit *u, uint32_t nparams,
                                const FxWhere *where, uint32_t nwhere) {
    Req r;
    GParam *gp;
    uint32_t i;
    FxDecl *info = fx_decl_info(f, decl);

    memset(&r, 0, sizeof r);
    r.def = decl;
    r.name = info ? info->name : 0;
    r.unit = u;
    r.at = f->tf.at;
    gp = fx_alloc(f, (size_t)(nparams ? nparams : 1) * sizeof *gp);
    {
        TyFixDecl *td = tyfix_find(&f->tf, decl);

        for (i = 0; i < nparams; i++) {
            gp[i].name = td && i < TYFIX_MAX_PARAMS ? td->params[i] : 0;
            gp[i].kind = GP_TYPE;
            gp[i].cty = NULL;
        }
    }
    r.gen.owner = decl;
    r.gen.params = gp;
    r.gen.nparams = nparams;
    if (nwhere) {
        Pred *ps = fx_alloc(f, (size_t)nwhere * sizeof *ps);

        for (i = 0; i < nwhere; i++) {
            ps[i].req = where[i].req;
            ps[i].args = (const Type **)where[i].args;
            ps[i].nargs = where[i].n;
            ps[i].at = f->tf.at;
        }
        r.gen.where = ps;
        r.gen.nwhere = nwhere;
    }
    return req_add(f->g, &r);
}

/* A fresh requirement declaration named `name`; the trailing arguments are the
   prerequisite ReqIds (terminated by 0), each over this requirement's leading
   parameters. */
static inline ReqId fx_req(Fx *f, const char *name, FxUnit *u, uint32_t nparams, ...) {
    Decl decl = fx_decl(f, name, u, DC_REQ, nparams);
    FxWhere ws[8];
    uint32_t nw = 0;
    va_list ap;

    va_start(ap, nparams);
    while (nw < 8) {
        ReqId pre = va_arg(ap, ReqId);
        const Req *pr;
        const Type **args;
        uint32_t j, np;

        if (pre == 0)
            break;
        pr = req_get(f->g, pre);
        np = pr ? pr->gen.nparams : 1;
        args = fx_alloc(f, (size_t)(np ? np : 1) * sizeof *args);
        for (j = 0; j < np; j++)
            args[j] = fx_param(f, decl, j);
        ws[nw].req = pre;
        ws[nw].args = args;
        ws[nw].n = np;
        nw++;
    }
    va_end(ap);
    return fx_req_decl(f, decl, u, nparams, ws, nw);
}

static inline bool fx_bind(Fx *f, ReqId r) {
    return req_bind_known(f->g, r);
}

/* Mark parameter `idx` of the registered requirement `id` as an `out`
   (determining) parameter - the fixture counterpart of an `out` prefix in the
   source declaration (ISS-681).  The requirement record is immutable once
   req_add copied it, so the registry's copy grows a fresh GParam vector. */
static inline void fx_req_out(Fx *f, ReqId id, uint32_t idx) {
    Req *r = (Req *)req_get(f->g, id);
    GParam *gp;

    if (!r || idx >= r->gen.nparams)
        return;
    gp = fx_alloc(f, (size_t)r->gen.nparams * sizeof *gp);
    if (r->gen.nparams)
        memcpy(gp, r->gen.params, (size_t)r->gen.nparams * sizeof *gp);
    gp[idx].is_out = true;
    r->gen.params = gp;
}

/* Registers the prelude requirement `k` and binds it through fx_wk, so
   req_known(k) answers and the RQ_* flags are set by the real
   req_bind_known path.  Returns 0 when the fixture knows no such name.  The
   prelude's six determining requirements declare their second parameter `out`
   (ISS-681), so the fixture marks it the same way. */
static inline ReqId fx_prelude_req(Fx *f, PreludeReq k, uint32_t nparams) {
    Decl d = fx_wk_decl(f, k);
    ReqId r;

    if (!d)
        return 0;
    r = req_by_decl(f->g, d);
    if (r)
        return r;
    r = fx_req_decl(f, d, f->prelude_unit, nparams, NULL, 0);
    fx_bind(f, r);
    if (nparams >= 2 && (k == PR_ITERATOR || k == PR_INTO_ITER || k == PR_AS_SLICE ||
                         k == PR_AS_SLICE_MUT || k == PR_DEREF || k == PR_DEREF_MUT))
        fx_req_out(f, r, 1);
    return r;
}


/* ---- satisfactions ---- */

/* A satisfaction declaration, which owns its parameters: build the arguments
   of a generic satisfaction with fx_param(f, decl, i). */
static inline Decl fx_sat_decl(Fx *f, FxUnit *u, uint32_t nparams) {
    return fx_decl(f, "satisfy", u, DC_SAT, nparams);
}

/* The record, not added to the table.  Type parameters are taken from the
   declaration (all GP_TYPE, named T0.. as fx_decl names them).

   Build a generic satisfaction's arguments from the parameters of the SAME
   declaration the record is made under:

       Decl d = fx_sat_decl(f, u, 1);
       const Type *t = fx_param(f, d, 0);
       fx_sat_g(f, d, req, u, (const Type *[]){ t }, 1, NULL, 0);

   A parameter of a different declaration is rigid (it is not a variable of the
   record's owner), so nothing matches or overlaps it - an easy way to write a
   test that proves nothing. */
static inline const Sat *fx_sat_rec(Fx *f, Decl def, ReqId req, FxUnit *u,
                                    const Type *const *args, uint32_t nargs,
                                    const FxWhere *where, uint32_t nwhere) {
    FxDecl *info = fx_decl_info(f, def);
    TyFixDecl *td = tyfix_find(&f->tf, def);
    Sat *s = fx_alloc(f, sizeof *s);
    uint32_t i, nparams = info ? info->nparams : 0;

    memset(s, 0, sizeof *s);
    s->def = def;
    s->req = req;
    s->unit = u;
    s->at = f->tf.at;
    /* The record outlives the call (the table keeps a copy of it), so the
       argument vector is copied into the fixture's arena: `fx_sat0(f, r, u,
       &vi, 1)` with a local array is the documented shape. */
    if (nargs) {
        const Type **v = fx_alloc(f, (size_t)nargs * sizeof *v);

        for (i = 0; i < nargs; i++)
            v[i] = args[i];
        ((Sat *)s)->args = v;
    }
    s->nargs = nargs;
    s->gen.owner = def;
    s->gen.nparams = nparams;
    if (nparams) {
        GParam *gp = fx_alloc(f, (size_t)nparams * sizeof *gp);

        for (i = 0; i < nparams; i++) {
            memset(&gp[i], 0, sizeof gp[i]);
            gp[i].name = td && i < TYFIX_MAX_PARAMS ? td->params[i] : 0;
            gp[i].kind = GP_TYPE;
        }
        s->gen.params = gp;
    }
    if (nwhere) {
        Pred *ps = fx_alloc(f, (size_t)nwhere * sizeof *ps);

        for (i = 0; i < nwhere; i++) {
            ps[i].req = where[i].req;
            ps[i].args = (const Type **)where[i].args;
            ps[i].nargs = where[i].n;
            ps[i].at = f->tf.at;
        }
        s->gen.where = ps;
        s->gen.nwhere = nwhere;
    }
    return s;
}

static inline SatId fx_sat_add(Fx *f, const Sat *s) {
    return sattab_add(f->g, s);
}

/* A concrete satisfaction (no parameters, no `where`). */
static inline SatId fx_sat0(Fx *f, ReqId req, FxUnit *u, const Type *const *args,
                            uint32_t nargs) {
    Decl d = fx_sat_decl(f, u, 0);

    return fx_sat_add(f, fx_sat_rec(f, d, req, u, args, nargs, NULL, 0));
}

/* A satisfaction over the parameters of `def`, added to the table. */
static inline SatId fx_sat_g(Fx *f, Decl def, ReqId req, FxUnit *u, const Type *const *args,
                             uint32_t nargs, const FxWhere *where, uint32_t nwhere) {
    return fx_sat_add(f, fx_sat_rec(f, def, req, u, args, nargs, where, nwhere));
}

/* `unsafe satisfy R(...)`: the only form Send/Sync accept from a unit. */
static inline SatId fx_sat_unsafe(Fx *f, ReqId req, FxUnit *u, const Type *const *args,
                                  uint32_t nargs) {
    Decl d = fx_sat_decl(f, u, 0);
    Sat *s = (Sat *)fx_sat_rec(f, d, req, u, args, nargs, NULL, 0);

    if (s)
        s->is_unsafe = true;
    return fx_sat_add(f, s);
}

/* The table record itself, for a test that sets `binds`, `laws` or `clauses`
   after the satisfaction was added (the table owns a copy of the record). */
static inline Sat *fx_sat_mut(Fx *f, SatId id) {
    return (Sat *)sat_get(f->g, id);
}

/* Binds operation `op` of the satisfaction's requirement to the function
   `fn` (`const equals = vec_equals;` in the source). */
static inline void fx_sat_bind(Fx *f, SatId id, uint32_t op, Decl fn) {
    Sat *s = fx_sat_mut(f, id);
    SatBind *bs;
    uint32_t i;

    if (!s)
        return;
    bs = fx_alloc(f, (size_t)(s->nbinds + 1) * sizeof *bs);
    for (i = 0; i < s->nbinds; i++)
        bs[i] = s->binds[i];
    memset(&bs[s->nbinds], 0, sizeof bs[0]);
    bs[s->nbinds].op = op;
    bs[s->nbinds].fn = fn;
    bs[s->nbinds].at = f->tf.at;
    s->binds = bs;
    s->nbinds++;
}

/* A `where` entry: the trailing arguments are the Types, terminated by NULL. */
static inline FxWhere fx_where(Fx *f, ReqId req, ...) {
    const Type *args[8];
    uint32_t n = 0;
    FxWhere w;
    va_list ap;

    va_start(ap, req);
    while (n < 8) {
        const Type *t = va_arg(ap, const Type *);

        if (!t)
            break;
        args[n++] = t;
    }
    va_end(ap);
    w.req = req;
    w.n = n;
    if (n) {
        const Type **copy = fx_alloc(f, (size_t)n * sizeof *copy);
        uint32_t i;

        for (i = 0; i < n; i++)
            copy[i] = args[i];
        w.args = copy;
    } else {
        w.args = NULL;
    }
    return w;
}

/* ---- Generics and the environment ---- */

/* Records the Generics of `decl` (a struct, enum or fn) with the given `where`,
   so env_add_implied finds it; type parameters come from the declaration. */
static inline const Generics *fx_gen_def(Fx *f, Decl decl, const FxWhere *where,
                                         uint32_t nwhere) {
    FxDecl *info = fx_decl_info(f, decl);
    TyFixDecl *td = tyfix_find(&f->tf, decl);
    Generics *gs = fx_alloc(f, sizeof *gs);
    uint32_t i, nparams = info ? info->nparams : 0;

    memset(gs, 0, sizeof *gs);
    gs->owner = decl;
    if (nparams) {
        GParam *gp = fx_alloc(f, (size_t)nparams * sizeof *gp);

        for (i = 0; i < nparams; i++) {
            memset(&gp[i], 0, sizeof gp[i]);
            gp[i].name = td && i < TYFIX_MAX_PARAMS ? td->params[i] : 0;
            gp[i].kind = GP_TYPE;
        }
        gs->params = gp;
        gs->nparams = nparams;
    }
    if (nwhere) {
        Pred *ps = fx_alloc(f, (size_t)nwhere * sizeof *ps);

        for (i = 0; i < nwhere; i++) {
            ps[i].req = where[i].req;
            ps[i].args = (const Type **)where[i].args;
            ps[i].nargs = where[i].n;
            ps[i].at = f->tf.at;
        }
        gs->where = ps;
        gs->nwhere = nwhere;
    }
    gen_def(f->g, decl, gs);
    return gs;
}

/* An environment over a list of predicates, with no declaration behind it
   (the shape of a function's own `where`). */
static inline Env *fx_env(Fx *f, const FxWhere *where, uint32_t nwhere) {
    Generics *gs = fx_alloc(f, sizeof *gs);
    uint32_t i;

    memset(gs, 0, sizeof *gs);
    if (nwhere) {
        Pred *ps = fx_alloc(f, (size_t)nwhere * sizeof *ps);

        for (i = 0; i < nwhere; i++) {
            ps[i].req = where[i].req;
            ps[i].args = (const Type **)where[i].args;
            ps[i].nargs = where[i].n;
            ps[i].at = f->tf.at;
        }
        gs->where = ps;
        gs->nwhere = nwhere;
    }
    return env_new(f->g, gs);
}

/* ---- lifecycle ---- */

static inline void fx_free(Fx *f) {
    gen_free(f->g);
    f->g = NULL;
    tyfix_free(&f->tf);
    memset(f, 0, sizeof *f);
}

static inline void fx_new(Fx *f) {
    uint32_t k;

    memset(f, 0, sizeof *f);
    tyfix_new(&f->tf);
    f->ar = f->tf.arena;
    f->host.ud = f;
    f->host.decl_unit = fx_host_decl_unit;
    f->host.decl_class = fx_host_decl_class;
    f->host.decl_name = fx_host_decl_name;
    f->host.unit_is_prelude = fx_host_unit_is_prelude;
    f->host.unit_imports = fx_host_unit_imports;
    f->host.wk = fx_wk;
    f->host.unit_name = fx_host_unit_name;
    f->prelude_unit = fx_unit(f, "prelude");
    fx_unit_prelude(f, f->prelude_unit);
    for (k = 0; k < (uint32_t)PR__COUNT; k++)
        f->prelude_decl[k] = fx_decl(f, req_known_name((PreludeReq)k), f->prelude_unit, DC_REQ, 1);
    f->g = gen_new(f->ar, f->tf.tc, f->tf.names, f->tf.diags, &f->host);
    param_oracle_install(f->g);
}

#endif
