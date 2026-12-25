/* ==========================================================================
 * the SIR emitter's per-unit context (Emit) and the entry points
 * shared by the per-kind emitters.
 *
 * The c26-c35 files already own the closed-kind statement, terminator and
 * rvalue switches (emit_sir_stmt.c, emit_term.c, emit_call.c). This file
 * provides their missing targets and the public helpers a driver or a later
 * intrinsic emitter calls: emit_printf, emit_rv_other/emit_rv_closure and the
 * drop statement. emit_type_name lives beside the cty_* type layer in
 * ctype.c; it is declared here in emit.h/lower.h and defined once.
 * ========================================================================== */

#include "lower/emit_int.h"
#include "lower/vtable.h"
#include "lower/closure.h"
#include "lower/enum_c.h"
#include "lower/mono.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "check/check.h"
#include "sema/generics.h"
#include "sema/reqs.h"

/* ---- unit context ---- */

void emit_unit_ctx_init(Emit *e, const LowerOpts *o, const SirUnit *u,
                        Arena *a, Cw *cw, Cw *strict_cw, Diags *d,
                        const LayoutModel *model) {
    const HirUnit *hu = u ? lv_s_unit_hir(u) : NULL;
    GenCtx *g = NULL;
    TyCtx *tc = NULL;
    const char *disp = o ? o->display_path : NULL;

    if (!e)
        return;
    memset(e, 0, sizeof *e);
    e->a = a;
    e->arena = a;
    e->o = o;
    e->opts = o;
    e->d = d;
    e->u = u;
    e->unit = u;
    e->hu = hu;
    e->cw = cw;
    e->cw_main = cw;
    e->strict_cw = strict_cw;
    e->cw_strict = strict_cw;
    e->model = model;
    if (o) {
        e->cfg = o->cfg;
        e->cc = o->cc;
        e->line_directives = o->line_directives;
        e->test_mode = o->test_mode;
        e->bounds_checks = o->bounds_checks;
        e->discharged = o->discharged;
        e->discharged_cx = o->discharged_cx;
        e->chk = o->chk;
        g = o->gen ? o->gen : (o->chk ? o->chk->gen : NULL);
        e->gen = g;
        if (o->chk && o->chk->tc)
            tc = o->chk->tc;
        else if (g)
            tc = g->tc;
    }
    e->tc = tc;
    e->tctx = tc;
    if (g && g->tcx) {
        e->sema_tc = g->tcx;
        if (!e->sema)
            e->sema = g->tcx->sema;
    }
    if (!e->sema && o && o->chk)
        e->sema = o->chk->sema;
    if (!disp && hu && hu->mod)
        disp = (hu->mod->rel && hu->mod->rel[0]) ? hu->mod->rel
                                                 : hu->mod->path;
    e->display_path = disp ? disp : "<input>";
    e->mono = o ? mono_new(a, o) : NULL;
    if (e->mono && tc)
        mono_set_tyctx(e->mono, tc);
    e->mg = a ? mg_new(a) : NULL;
    e->hdr = a ? nameset_new(a) : NULL;
    e->sum = a ? summary_new(a) : NULL;
    e->restrict_off = false;
}

void emit_unit_ctx_done(Emit *e) {
    if (!e)
        return;
    /* Every allocation belongs to the caller's arena. Clear the pointers to
       the writers' active state so a caller cannot mistake the context for a
       live one after the lower_unit call returns. */
    e->cw = NULL;
    e->cw_main = NULL;
    e->strict_cw = NULL;
    e->cw_strict = NULL;
    e->body = NULL;
    e->fn = NULL;
    e->indent = 0;
}

/* ---- public output entry points ---- */

void emit_printf(Emit *e, const char *fmt, ...) {
    va_list ap, ap2;
    int n;
    char *buf;
    Arena *a;
    size_t k, i;
    char pad[64];

    if (!e || !e->cw || !fmt)
        return;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0) {
        va_end(ap2);
        return;
    }
    a = e->a ? e->a : cw_arena(e->cw);
    buf = a ? arena_alloc(a, (size_t)n + 1) : NULL;
    if (!buf) {
        va_end(ap2);
        return;
    }
    vsnprintf(buf, (size_t)n + 1, fmt, ap2);
    va_end(ap2);
    if (e->org)
        cw_line(e->cw, CW_FUNCS, lv_origin_pos(e->org));
    k = e->indent ? (size_t)e->indent * 4u : 0u;
    if (k >= sizeof pad)
        k = sizeof pad - 1;
    for (i = 0; i < k; i++)
        pad[i] = ' ';
    pad[k] = 0;
    cw_printf(e->cw, CW_FUNCS, "%s%s\n", pad, buf);
}

/* Format one line of drop glue into the active section: CW_FUNCS in a
   function body, or CW_DATA while a drop helper definition is being built
   (definitions sit after the prototypes and before the function bodies). */
static void drop_printf(Emit *e, const char *fmt, ...) {
    va_list ap, ap2;
    CwSec sec;
    int n;
    char *buf;
    Arena *a;
    size_t k, i;
    char pad[64];

    if (!e || !e->cw || !fmt)
        return;
    sec = e->drop_in_helper ? CW_DATA : CW_FUNCS;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0) {
        va_end(ap2);
        return;
    }
    a = e->a ? e->a : cw_arena(e->cw);
    buf = a ? arena_alloc(a, (size_t)n + 1) : NULL;
    if (!buf) {
        va_end(ap2);
        return;
    }
    vsnprintf(buf, (size_t)n + 1, fmt, ap2);
    va_end(ap2);
    if (e->org && sec == CW_FUNCS)
        cw_line(e->cw, sec, lv_origin_pos(e->org));
    k = e->indent ? (size_t)e->indent * 4u : 0u;
    if (k >= sizeof pad)
        k = sizeof pad - 1;
    for (i = 0; i < k; i++)
        pad[i] = ' ';
    pad[k] = 0;
    cw_printf(e->cw, sec, "%s%s\n", pad, buf);
}

/* Emit a call to the user Drop(T) implementation bound function for `ty` on
   the C place `place` (an address for the mutable receiver). Returns true
   when an implementation was found and the call emitted. */
static bool emit_drop_sat(Emit *e, const Type *ty, const char *place) {
    ReqId rid;

    if (!e || !e->gen || !ty || !place)
        return false;
    rid = req_known(e->gen, PR_DROP);
    if (!rid)
        return false;
    {
        const Env *env = e->fn ? env_of(e->gen, e->fn) : gen_env(e->gen);
        Resolution res;
        const Sat *sat;
        const Req *req;
        const HirDef *bound = NULL;
        int opi;
        uint32_t i;

        if (!env)
            env = gen_env(e->gen);
        res = req_resolve(e->gen, env, rid, &ty, 1, RM_STRICT);
        if (res.kind != RES_FOUND || !res.sat)
            return false;
        sat = res.sat;
        req = req_get(e->gen, rid);
        opi = req && req->nops ? 0 : -1;
        for (i = 0; i < sat->nbinds; i++) {
            if (opi < 0 || (int)sat->binds[i].op == opi) {
                bound = (const HirDef *)sat->binds[i].fn;
                break;
            }
        }
        if (!bound)
            return false;
        {
            const char *cname = NULL;

            if (e->mono && lv_fn_needs_mono(bound)) {
                const Type *sta[16];
                uint32_t nsta = 0;

                for (i = 0; i < sat->gen.nparams && nsta < 16; i++) {
                    const TyArg *ta;

                    if (sat->gen.params[i].kind != GP_TYPE)
                        continue;
                    ta = subst_get(&res.sb, sat->def, i);
                    if (!ta && sat->gen.owner && sat->gen.owner != sat->def)
                        ta = subst_get(&res.sb, sat->gen.owner, i);
                    if (ta && ta->k == TA_TYPE && ta->ty)
                        sta[nsta++] = ta->ty;
                    else {
                        nsta = 0;
                        break;
                    }
                }
                {
                    const Inst *in = mono_request(e->mono, bound, sta, nsta, NULL, 0);

                    cname = in ? name_inst(e, in) : name_def(e, bound);
                }
            } else {
                cname = name_def(e, bound);
            }
            if (!cname || !cname[0])
                return false;
            (void)emit_import_proto(e, bound);
            sumry_note_call(e, cname);
            drop_printf(e, "%s(&(%s));", cname, place);
            return true;
        }
    }
}

/* Host metadata for the active type context, used by the drop glue. */
static const TyHost *drop_host(Emit *e) {
    const TyCtx *tc = NULL;

    if (!e)
        return NULL;
    tc = e->tctx ? e->tctx : (e->cw ? cw_tyctx(e->cw) : NULL);
    return tc ? tyctx_host(tc) : NULL;
}

static const char *drop_sym(Emit *e, Sym s) {
    const TyCtx *tc = e ? (e->tctx ? e->tctx : (e->cw ? cw_tyctx(e->cw) : NULL)) : NULL;

    if (!s)
        return "";
    if (tc) {
        const char *p = tyctx_sym_str(tc, s);

        if (p && p[0])
            return p;
    }
    return intern_str_any(s);
}

/* §10.3/Q75: does a value of this type need a drop (its own Drop or an
   owned/deeply droppable part)? Mirrors the sema predicate over the HIR
   host so the glue emits nothing for a plain struct or scalar. */
static bool drop_needs(Emit *e, const Type *t, unsigned depth) {
    const TyHost *h;
    uint32_t flags, i, n, nv;

    t = t ? ty_prune(t) : NULL;
    if (!t || depth > 64)
        return false;
    switch (t->kind) {
    case TY_OWN:
        return true;
    case TY_DYN:
        return (uint8_t)(t->aux & 3u) == (uint8_t)DYN_OWN;
    case TY_PARAM:
        return true;
    case TY_ARRAY:
        return drop_needs(e, t->elem, depth + 1);
    case TY_TUPLE:
        for (i = 0; i < t->n; i++)
            if (drop_needs(e, t->kids[i], depth + 1))
                return true;
        return false;
    case TY_ADT:
        h = drop_host(e);
        if (!h || !h->flags)
            return false;
        flags = h->flags(h->self, t->decl, NULL);
        if (flags & ADF_HAS_DROP)
            return true;
        if (flags & (ADF_HELD | ADF_OPAQUE))
            return false;
        if (flags & ADF_ENUM) {
            nv = h->nvariants ? h->nvariants(h->self, t->decl) : 0;
            for (i = 0; i < nv; i++) {
                n = h->variant_nfields ? h->variant_nfields(h->self, t, i) : 0;
                for (uint32_t k = 0; k < n; k++) {
                    const Type *ft = h->variant_field
                        ? h->variant_field(h->self, t, i, k) : NULL;

                    if (drop_needs(e, ft, depth + 1))
                        return true;
                }
            }
            return false;
        }
        if (!(flags & (ADF_STRUCT | ADF_UNION)) || !h->nfields || !h->field)
            return false;
        n = h->nfields(h->self, t);
        for (i = 0; i < n; i++)
            if (drop_needs(e, h->field(h->self, t, i), depth + 1))
                return true;
        return false;
    default:
        return false;
    }
}

/* A numeric tag literal for a payload-enum variant, matching emit_variant.c
   and the representation chosen by emit_payload_enum. */
static const char *drop_tag_lit(Emit *e, const TyHost *h, const Type *ty,
                                uint32_t v, uint32_t nv) {
    uint64_t disc = v;
    const Type *under;

    if (h->variant_disc)
        (void)h->variant_disc(h->self, ty->decl, v, &disc);
    under = enum_underlying_ty(e->tctx ? e->tctx : cw_tyctx(e->cw), h, ty);
    if (under) {
        const char *lit = enum_disc_lit(e->cw, under, disc);

        if (lit)
            return lit;
    }
    return em_fmt(e, "((%s)%lluu)",
                  nv <= 256 ? "uint8_t" : (nv <= 65536 ? "uint16_t" : "uint32_t"),
                  (unsigned long long)disc);
}

static void drop_inner(Emit *e, Type *t, const char *place);

/* The body of one ADT drop helper on place "(*sc_p)": own Drop first, then
   fields in reverse declaration order (the active variant's payload for a
   tagged union). Recursive aggregate types call the helper again instead of
   expanding forever. */
static void drop_adt_body(Emit *e, const Type *ty, const char *place) {
    const TyHost *h = drop_host(e);
    uint32_t flags = (h && h->flags) ? h->flags(h->self, ty->decl, NULL) : 0;

    if (h && (flags & ADF_STRUCT) && !(flags & ADF_HELD) &&
        h->nfields && h->field && h->field_name) {
        uint32_t n = h->nfields(h->self, ty), i;

        for (i = n; i > 0; i--) {
            const Type *ft = h->field(h->self, ty, i - 1);
            const char *nm = drop_sym(e, h->field_name(h->self, ty->decl, i - 1));
            const char *fn;

            if (!ft || !nm || !nm[0] || !drop_needs(e, ft, 0))
                continue;
            fn = cname_escape(e->a ? e->a : cw_arena(e->cw), nm, NULL);
            drop_inner(e, (Type *)ft, em_fmt(e, "(%s).%s", place, fn));
        }
    } else if (h && (flags & ADF_ENUM) && !(flags & ADF_HELD) &&
               h->variant_nfields && h->variant_field && h->variant_name) {
        uint32_t nv = h->nvariants ? h->nvariants(h->self, ty->decl) : 0;
        bool first = true;
        uint32_t v;

        for (v = 0; v < nv; v++) {
            uint32_t nf = h->variant_nfields(h->self, ty, v);
            const char *vn, *lit;
            bool vdrop = false;
            uint32_t k;

            for (k = 0; k < nf; k++) {
                const Type *ft = h->variant_field(h->self, ty, v, k);

                if (drop_needs(e, ft, 0))
                    vdrop = true;
            }
            if (!vdrop)
                continue;
            vn = drop_sym(e, h->variant_name(h->self, ty->decl, v));
            lit = drop_tag_lit(e, h, ty, v, nv);
            if (!vn || !vn[0] || !lit)
                continue;
            {
                const char *esc = cname_escape(e->a ? e->a : cw_arena(e->cw),
                                               vn, NULL);

                drop_printf(e, "%s ((%s).tag == %s) {", first ? "if" : "else if",
                            place, lit);
                for (k = nf; k > 0; k--) {
                    const Type *ft = h->variant_field(h->self, ty, v, k - 1);
                    char *pp;

                    if (!drop_needs(e, ft, 0))
                        continue;
                    pp = nf == 1
                        ? em_fmt(e, "(%s).payload.%s", place, esc)
                        : em_fmt(e, "(%s).payload.%s.f%u", place, esc, k - 1);
                    drop_inner(e, (Type *)ft, pp);
                }
                drop_printf(e, "}");
                first = false;
            }
        }
    }
}

typedef struct DropHelper {
    Cw *cw;                      /* writer that owns prototype and definition */
    const Type *ty;              /* monomorphised ADT type */
    char *name;                  /* C helper name */
    char *ctype;                 /* C spelling of the pointed-to type */
    int state;                   /* 0 queued, 1 building, 2 done */
    struct DropHelper *next;
} DropHelper;

/* Register (once per writer and type) a static helper taking a pointer to
   the ADT value, and emit its prototype. The definition is built when the
   outermost emit_drop finishes, so a recursive field only names the call. */
static const char *drop_helper(Emit *e, const Type *ty) {
    const char *tag = em_type_name(e, ty);
    char *name;
    DropHelper *h;

    if (!tag || !tag[0])
        return NULL;
    name = em_fmt(e, "sc_dropg_%s", tag);
    for (h = e->drop_helpers; h; h = h->next)
        if (h->cw == e->cw && strcmp(h->name, name) == 0)
            return h->name;
    h = arena_alloc(e->a ? e->a : cw_arena(e->cw), sizeof *h);
    h->cw = e->cw;
    h->ty = ty;
    h->name = name;
    h->ctype = em_fmt(e, "%s", tag);
    h->state = 0;
    h->next = e->drop_helpers;
    e->drop_helpers = h;
    cw_printf(e->cw, CW_PROTOS, "static void %s(%s *sc_p);\n",
              h->name, h->ctype);
    return h->name;
}

static void drop_build_helper(Emit *e, DropHelper *h) {
    bool saved_helper = e->drop_in_helper;
    unsigned saved_indent = e->indent;
    const SirOrigin *saved_org = e->org;

    h->state = 1;
    e->drop_in_helper = true;
    e->indent = 1;
    e->org = NULL;
    cw_printf(e->cw, CW_DATA, "static void %s(%s *sc_p)\n{\n",
              h->name, h->ctype);
    cw_printf(e->cw, CW_DATA, "    (void)sc_p;\n");
    drop_adt_body(e, h->ty, "(*sc_p)");
    cw_printf(e->cw, CW_DATA, "}\n");
    h->state = 2;
    e->drop_in_helper = saved_helper;
    e->indent = saved_indent;
    e->org = saved_org;
}

static void drop_drain(Emit *e) {
    for (;;) {
        DropHelper *h;

        for (h = e->drop_helpers; h; h = h->next)
            if (h->state == 0)
                break;
        if (!h)
            break;
        drop_build_helper(e, h);
    }
}

static void drop_inner(Emit *e, Type *t, const char *place) {
    const Type *ty = t;

    if (!e || !e->cw || !t || !place || !place[0])
        return;
    if (e->mono)
        ty = mono_ty(e->mono, ty);
    ty = ty ? ty_prune(ty) : NULL;
    if (ty) {
        switch (ty->kind) {
        case TY_PRIM:
        case TY_PTR:
        case TY_REF:
        case TY_MUT:
        case TY_FN:
        case TY_PARAM:
        case TY_ERR:
            return;
        default:
            break;
        }
    }
    if (ty && ty->kind == TY_OWN && ty->elem && ty->elem->kind == TY_FN) {
        drop_printf(e, "if ((%s).drop && (%s).env) { (%s).drop((%s).env); }",
                    place, place, place, place);
        return;
    }
    if (ty && ty->kind == TY_DYN && (uint8_t)(ty->aux & 3u) == (uint8_t)DYN_OWN) {
        emit_vtable_type_for_dyn(e, ty);
        drop_printf(e,
                    "if ((%s).vt && (%s).vt->drop) { (%s).vt->drop((%s).data); }",
                    place, place, place, place);
        return;
    }
    if (ty && ty->kind == TY_OWN && ty->elem) {
        /* `own(T)` releases the pointee (its user Drop, if any, and then its
           fields), then the heap shell allocated by box/box_zeroed. */
        const Type *elem = ty->elem;
        char *pointee = em_fmt(e, "(*%s)", place);

        if (e->mono)
            elem = mono_ty(e->mono, elem);
        if (elem && drop_needs(e, elem, 0))
            drop_inner(e, (Type *)elem, pointee);
        if (em_is_gc_carrying(e, elem)) {
            cw_include(e->cw, "craft_gc.h", false);
            sumry_note_cap(e, CAP_GC);
            drop_printf(e, "sc_gc_free_traced((void *)(%s));", place);
        } else {
            cw_include(e->cw, "stdlib.h", true);
            drop_printf(e, "free((void *)(%s));", place);
        }
        return;
    }
    if (ty && ty->kind == TY_ARRAY && ty->elem && drop_needs(e, ty->elem, 0)) {
        uint64_t n = (ty->len && ty->len->k == CONST_VAL) ? ty->len->val : 0;

        if (n > 0) {
            uint32_t id = e->ntmp++;

            /* Arrays lower to a wrapper struct with member `a[N]` (§4.3). */
            drop_printf(e, "{ uint64_t sc_di%u = %lluu;", id,
                        (unsigned long long)n);
            drop_printf(e, "while (sc_di%u > 0) { sc_di%u--;", id, id);
            drop_inner(e, (Type *)ty->elem,
                       em_fmt(e, "(%s).a[sc_di%u]", place, id));
            drop_printf(e, "} }");
            return;
        }
    }
    if (ty && ty->kind == TY_TUPLE) {
        bool any = false;
        uint32_t i;

        for (i = ty->n; i > 0; i--) {
            const Type *ft = ty->kids ? ty->kids[i - 1] : NULL;

            if (!drop_needs(e, ft, 0))
                continue;
            drop_inner(e, (Type *)ft, em_fmt(e, "(%s).f%u", place, i - 1));
            any = true;
        }
        if (any)
            return;
    }
    {
        const TyHost *h = drop_host(e);
        uint32_t flags = (h && h->flags && ty && ty->decl)
                             ? h->flags(h->self, ty->decl, NULL) : 0;

        if (h && ty && ty->kind == TY_ADT && (flags & ADF_HAS_DROP) &&
            emit_drop_sat(e, ty, em_fmt(e, "(%s)", place))) {
            const char *hn;

            if (!drop_needs(e, ty, 0))
                return;
            hn = drop_helper(e, ty);
            if (!hn)
                goto fallback;
            drop_printf(e, "%s(&(%s));", hn, place);
            return;
        }
    }
    if (ty && ty->kind == TY_ADT) {
        const char *hn;

        if (!drop_needs(e, ty, 0))
            goto fallback;
        hn = drop_helper(e, ty);
        if (!hn)
            goto fallback;
        drop_printf(e, "%s(&(%s));", hn, place);
        return;
    }
fallback:
    /* The remaining drop glue bodies are supplied by the lowering stage's glue emitter. */
    drop_printf(e, "(void)0; /* drop */");
}

void emit_drop(Emit *e, const Type *t, const char *place) {
    drop_inner(e, (Type *)t, place);
    drop_drain(e);
}

/* ---- rvalue fallbacks ---- */

static bool emit_rv_discr(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const SirPlace *p = lv_rvalue_place(rv);
    const Type *rt, *sty;
    const char *ct, *dname, *pex;

    if (!e || !e->cw || !dst || !rv || !p)
        return false;
    rt = em_ty(e, lv_rvalue_ty(rv));
    sty = emit_place_type(e, p);
    ct = rt ? em_type_name(e, rt) : NULL;
    pex = emit_place_text(e, p);
    dname = emit_place_text(e, dst);
    if (!ct || !pex || !dname)
        return false;
    if (sty && sty->kind == TY_ADT && !em_is_plain_enum(e, sty))
        em_printf(e, "%s = ((%s)((%s).tag));", dname, ct, pex);
    else
        em_printf(e, "%s = ((%s)(%s));", dname, ct, pex);
    return true;
}

static bool emit_rv_box(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const Type *rt, *pointee;
    const char *ct, *dname, *val;
    const SirOperand *op;
    unsigned line = 1, col = 1;
    uint32_t n;
    bool zeroed, traced;

    if (!e || !e->cw || !dst || !rv)
        return false;
    rt = em_ty(e, lv_rvalue_ty(rv));
    if (!rt || rt->kind != TY_OWN || !rt->elem)
        return false;
    pointee = rt->elem;
    ct = em_type_name(e, rt);
    if (!ct)
        return false;
    dname = emit_place_text(e, dst);
    if (!dname)
        return false;
    zeroed = lv_rvalue_sub(rv) == (uint8_t)IN_BOX_ZEROED;
    op = lv_rvalue_nops(rv) > 0 ? lv_rvalue_op(rv, 0) : NULL;
    val = (!zeroed && op) ? emit_operand_text(e, op) : NULL;
    if (!zeroed && !val)
        return false;
    traced = lv_rvalue_traced(rv) || em_is_gc_carrying(e, pointee);
    if (traced) {
        cw_include(e->cw, "craft_gc.h", false);
        sumry_note_cap(e, CAP_GC);
    } else {
        cw_include(e->cw, "stdlib.h", true);
    }
    cw_include(e->cw, "craft_trap.h", false);
    em_line_col(e, &line, &col);
    n = e->ntmp++;
    em_printf(e, "{");
    if (traced)
        em_printf(e, "%s sc_bx%u = (%s)sc_gc_try_alloc_traced(sizeof(*sc_bx%u));",
                  ct, n, ct, n);
    else
        em_printf(e, "%s sc_bx%u = (%s)calloc(1, sizeof(*sc_bx%u));", ct, n, ct, n);
    em_printf(e, "if (sc_bx%u == 0) sc_trap(%s, %uu, %uu, SC_TRAP_ALLOC);",
              n, em_file(e), line, col);
    if (!zeroed)
        em_printf(e, "*sc_bx%u = %s;", n, val);
    em_printf(e, "%s = sc_bx%u;", dname, n);
    em_printf(e, "}");
    return true;
}

static const char *closure_parent_cname(Emit *e) {
    if (!e)
        return "fn";
    if (e->inst) {
        const char *n = name_inst(e, e->inst);

        if (n && n[0])
            return n;
    }
    if (e->fn) {
        const char *n = name_def(e, e->fn);

        if (n && n[0])
            return n;
    }
    return "fn";
}

const char *emit_closure_cname(Emit *e, const char *parent_cname, uint32_t ci) {
    return em_fmt(e, "sc_cl_%s_c%u",
                  (parent_cname && parent_cname[0]) ? parent_cname : "fn", ci);
}

const char *emit_closure_env_name(Emit *e, const char *parent_cname, uint32_t ci) {
    return em_fmt(e, "sc_clenv_%s_c%u",
                  (parent_cname && parent_cname[0]) ? parent_cname : "fn", ci);
}

uint32_t emit_closure_upvar_count(const SirBody *cb) {
    uint32_t i, n = 0;

    if (!cb || !cb->locals)
        return 0;
    for (i = 0; i < cb->nlocals; i++)
        if (cb->locals[i].flags & LF_UPVAR)
            n++;
    return n;
}

bool emit_closure_needs_env_param(const SirBody *parent, uint32_t ci,
                                  const SirBody *cb) {
    uint32_t bi, si;

    if (emit_closure_upvar_count(cb) > 0)
        return true;
    if (!parent || !parent->blocks)
        return false;
    for (bi = 0; bi < parent->nblocks; bi++) {
        for (si = 0; si < parent->blocks[bi].nstmt; si++) {
            const SirStmt *st = &parent->blocks[bi].stmt[si];
            const Type *t;

            if (st->kind != ST_ASSIGN || st->u.assign.rv.kind != RV_CLOSURE ||
                st->u.assign.rv.closure != ci)
                continue;
            t = st->u.assign.rv.ty ? ty_prune(st->u.assign.rv.ty) : NULL;
            if (t && (t->kind == TY_REF || t->kind == TY_MUT ||
                      t->kind == TY_OWN || t->kind == TY_GC))
                return true;
        }
    }
    return false;
}

const char *emit_closure_ensure_env(Emit *e, const SirBody *cb,
                                    const char *parent_cname, uint32_t ci) {
    const char *ename;
    uint32_t i, k = 0;

    if (!e || !e->cw || !cb)
        return NULL;
    if (emit_closure_upvar_count(cb) == 0)
        return NULL;
    ename = emit_closure_env_name(e, parent_cname, ci);
    if (!ename)
        return NULL;
    if (cw_once_shared(e->cw, ename)) {
        Sb sb;

        sb_init(&sb);
        sb_printf(&sb, "typedef struct %s {\n", ename);
        for (i = 0; i < cb->nlocals; i++) {
            char fname[32];
            const Type *ut;
            const char *decl;

            if (!(cb->locals[i].flags & LF_UPVAR))
                continue;
            ut = em_ty(e, cb->locals[i].ty);
            snprintf(fname, sizeof fname, "f%u", k++);
            decl = ut ? em_type_decl(e, ut, fname) : NULL;
            if (decl)
                sb_printf(&sb, "    %s;\n", decl);
        }
        if (k == 0)
            sb_puts(&sb, "    uint8_t _empty;\n");
        sb_printf(&sb, "} %s;\n", ename);
        cw_printf(e->cw, CW_TYPES, "%s", sb_str(&sb));
        sb_free(&sb);
    }
    return ename;
}

bool emit_rv_closure(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const char *dname, *pcn, *cname;
    const Type *ty;
    uint32_t ci, i;
    const SirBody *cb;

    if (!e || !e->cw || !e->body || !dst || !rv)
        return false;
    ci = rv->closure;
    if (ci >= e->body->nclosures || !e->body->closures ||
        !e->body->closures[ci])
        return false;
    cb = e->body->closures[ci];
    dname = emit_place_text(e, dst);
    ty = em_ty(e, lv_rvalue_ty(rv));
    pcn = closure_parent_cname(e);
    cname = emit_closure_cname(e, pcn, ci);
    if (!dname || !cname)
        return false;
    if (ty && ty->kind == TY_FN) {
        em_printf(e, "%s = %s;", dname, cname);
        return true;
    }
    if (ty && (ty->kind == TY_REF || ty->kind == TY_MUT) &&
        ty->elem && ty->elem->kind == TY_FN) {
        const char *cty = em_type_name(e, ty);
        const char *ename = emit_closure_ensure_env(e, cb, pcn, ci);
        char env_arg[64];

        if (!cty)
            return false;
        if (ename && rv->n > 0) {
            Sb sb;

            sb_init(&sb);
            sb_printf(&sb, "sc_clenv_%u = ((%s){ ", ci, ename);
            for (i = 0; i < rv->n; i++) {
                const char *op = emit_operand_text(e, &rv->ops[i]);

                if (i)
                    sb_puts(&sb, ", ");
                sb_printf(&sb, ".f%u = %s", i, op ? op : "0");
            }
            sb_puts(&sb, " });");
            em_printf(e, "%s", sb_str(&sb));
            sb_free(&sb);
            snprintf(env_arg, sizeof env_arg, "&sc_clenv_%u", ci);
        } else {
            snprintf(env_arg, sizeof env_arg, "(void *)0");
        }
        em_printf(e, "%s = ((%s){ .fn = %s, .env = %s });",
                  dname, cty, cname, env_arg);
        return true;
    }
    if (ty && (ty->kind == TY_OWN || ty->kind == TY_GC) &&
        ty->elem && ty->elem->kind == TY_FN) {
        const char *cty = em_type_name(e, ty);
        const char *ename = emit_closure_ensure_env(e, cb, pcn, ci);
        char env_arg[64];

        if (!cty)
            return false;
        if (ename && rv->n > 0) {
            char pvar[64];
            Sb sb;

            cw_include(e->cw, "stdlib.h", true);
            snprintf(pvar, sizeof pvar, "sc_clheap_%u", (unsigned)e->ntemp++);
            em_printf(e, "%s *%s = (%s *)malloc(sizeof(%s));",
                      ename, pvar, ename, ename);
            sb_init(&sb);
            sb_printf(&sb, "*%s = ((%s){ ", pvar, ename);
            for (i = 0; i < rv->n; i++) {
                const char *op = emit_operand_text(e, &rv->ops[i]);

                if (i)
                    sb_puts(&sb, ", ");
                sb_printf(&sb, ".f%u = %s", i, op ? op : "0");
            }
            sb_puts(&sb, " });");
            em_printf(e, "%s", sb_str(&sb));
            sb_free(&sb);
            snprintf(env_arg, sizeof env_arg, "%s", pvar);
        } else {
            snprintf(env_arg, sizeof env_arg, "(void *)0");
        }
        if (ty->kind == TY_OWN) {
            if (ename && rv->n > 0) {
                cw_include(e->cw, "stdlib.h", true);
                em_printf(e, "%s = ((%s){ .fn = %s, .drop = free, .env = %s });",
                          dname, cty, cname, env_arg);
            } else {
                em_printf(e, "%s = ((%s){ .fn = %s, .drop = (void (*)(void *))0, .env = %s });",
                          dname, cty, cname, env_arg);
            }
        } else {
            em_printf(e, "%s = ((%s){ .fn = %s, .env = %s });",
                      dname, cty, cname, env_arg);
        }
        return true;
    }
    return false;
}

bool emit_rv_other(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const Type *rt;
    uint8_t k;

    if (!e || !dst || !rv)
        return false;
    rt = em_ty(e, lv_rvalue_ty(rv));
    k = lv_rvalue_kind(rv);
    if (k == RV_USE)
        return emit_rv_use(e, dst, rv);
    if (rt && (rt->kind == TY_VEC || rt->kind == TY_MASK))
        return emit_vec_op(e, dst, rv);
    switch (k) {
    case RV_DISCR:
        return emit_rv_discr(e, dst, rv);
    case RV_BOX:
        return emit_rv_box(e, dst, rv);
    default:
        return false;
    }
}
