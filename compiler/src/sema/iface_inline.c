/* the `@inline` interface section (decisions).
 *
 * The section carries the HIR bodies an importer needs to instantiate a
 * generic or unfold a C.5-admissible function (language §2.1, rules.md C.5).
 * The container is the resolver's: the section is registered with
 * `iface_register_kind` and is written/read through the s-expression machinery
 * of `sexp.c` and `sci_ty.c`. the resolver's `.crafti` writer has no body serialiser (its
 * `@decls` `ctfn` records carry padded source text instead), so this file
 * carries the minimal HIR body codec. It reuses `sci_ty_to_sexp` /
 * `sci_ty_from_sexp` for types and const terms and writes only the HIR node
 * fields that `hir_build_*` fills. typeck-owned side data (`HirExpr.ty`,
 * `.ext`, `.ast`, `.hyg`, `.pos`) is not serialised: a body read back from an
 * interface is fresh, unchecked HIR for the importer to check/instantiate in
 * its own context. `HX_ORELSE`'s binder pattern is the one `.ext` value
 * `hir_build_expr.c` sets and is carried explicitly.
 *
 * SECTION GRAMMAR (one canonical line per record, as sexp_write emits):
 *
 *   (@inline
 *     (fn "REL" NAME (body BODY))
 *     (method "REL" NAME (self SELFNAME) (body BODY))
 *   )
 *
 * REL is the defining unit's display path. BODY is:
 *
 *   BODY:= (block (stmts STMT...) (tail EXPR|_))
 *   STMT:= (let PAT TYPE|_ EXPR|_) | (assign OP EXPR EXPR)
 *          | (expr EXPR) | (return EXPR|_)
 *          | (if EXPR BODY BODY|_) | (while EXPR BODY)
 *          | (for (local NAME)|_ EXPR BODY)
 *          | (for-c STMT|_ EXPR|_ STMT|_ BODY)
 *          | (match EXPR) | (break DREF|_) | (continue DREF|_)
 *          | (defer BODY) | (unsafe BODY) | (goto DREF|_)
 *          | (label DREF BODY) | (block F2 BODY)
 *          | (when-ct) | (other N)
 *   PAT:= wild | (bind NAME) | (lit EXPR) | (variant DREF PAT...)
 *          | (const DREF) | (tuple PAT...) | (struct DREF (field NAME PAT)...)
 *          | (or PAT...) | (range EXPR|_ EXPR|_) | (ref PAT)
 *          | (err) | (other N)
 *   DREF:= _ | (local NAME) | (gparam NAME) | (label NAME)
 *          | (ref "REL" NAME)
 *          | (mref "REL" PARENT NAME); field/variant of a type
 *   EXPR:= (err) | (int MAG BASE OVF SUFFIX) | (float "TEXT" SUFFIX)
 *          | (str "BYTES") | (char N) | (bool true|false) | (null)
 *          | (duration N) | (ctbytes (n N) (bytes "..."|_))
 *          | (ctval CVAL)
 *          | (local DREF) | (def DREF) | (qual DREF VIA)
 *          | (member EXPR NAME OP DEF)
 *          | (hxtype TYPE) | (call EXPR (args EXPR...) DEF)
 *          | (unary OP EXPR) | (binary OP EXPR EXPR)
 *          | (cast TYPE EXPR) | (index EXPR EXPR)
 *          | (sliceop EXPR EXPR EXPR) | (borrow OP EXPR) | (deref EXPR)
 *          | (or EXPR EXPR) | (orelse EXPR EXPR EXPR PAT|_)
 *          | (try EXPR) | (if EXPR EXPR EXPR)
 *          | (match EXPR (arms (arm PAT GUARD BODY)...))
 *          | (block F2 BODY) | (sizeof TYPE) | (alignof TYPE)
 *          | (array EXPR...) | (tuple EXPR...)
 *          | (structlit EXPR (field NAME EXPR)...)
 *          | (closure F2 (params (p NAME FLAGS TYPE)...) TYPE
 *                      (body BODY|_) (caps (cap DREF MODE)...) NCAPSWRITTEN)
 *          | (quote) | (other N)
 *   CVAL:= (noval) | (void) | (cint BITS SGN VALUE) | (cbool true|false)
 *          | (cchar N) | (cstr "BYTES") | (cbytes "BYTES")
 *          | (carray CVAL...) | (cslice CVAL...) | (ctuple CVAL...)
 *          | (cstruct DREF CVAL...) | (cenum DREF VARIANT CVAL...)
 *          | (ctype TYPE)
 *   TYPE:= the resolver's sci_ty.c type forms.
 *
 * Selection (iface_inline_exported): every `pub` function/method with a body
 * that is generic (a type/const/lifetime parameter in `as.fn.gen.params` or a
 * DK_TPARAM/DK_CPARAM/DK_LPARAM in `as.fn.params`) or C.5-admissible. A
 * `comptime fn` body already lives in `@decls` as a `ctfn` record and is not
 * repeated. The C.5 test is the local structural predicate below: the proof stage's
 * `c5_admissible` does not exist yet, so this is deliberately conservative
 * and has the one call site `iface_inline_exported` for proof to replace.
 *
 * Emptiness: the write callback emits nothing when no function qualifies, so
 * an interface of a unit without such bodies carries no `@inline` section and
 * existing `.crafti` files are byte-identical. Records follow `u->items` order
 * (declaration order), never hash-map order.
 *
 * Read path: `sci_read` dispatches registered sections before
 * `exports_from_sci` creates the module's stubs and passes Module = NULL, so
 * the callback validates the section and queues a copy of it on the Sema.
 * `iface_inline_attach` (or a read call that does receive a Module with
 * `exp`) materialises the bodies into HIR in the Sema arena and sets
 * `HirDef.as.fn.body` on the exported stubs; the generics stage's import wiring calls it after
 * `exports_from_sci`, before the importing unit is checked. */

#include "iface_inline.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ct/value.h"
#include "hir_core.h"
#include "prelude.h"
#include "scope.h"
#include "sci_int.h"
#include "sci_doc.h"
#include "sci_sections.h"
#include "sema.h"
#include "syntax/ast.h"

/* ---- small s-expression helpers ---- */

typedef struct Sn { SexpNode **v; size_t n, cap; } Sn;

static void sn_init(Sn *s) {
    s->v = NULL;
    s->n = s->cap = 0;
}

static void sn_push(Sn *s, SexpNode *x) {
    if (s->n == s->cap) {
        s->cap = s->cap ? s->cap * 2 : 8;
        s->v = xrealloc(s->v, s->cap * sizeof *s->v);
    }
    s->v[s->n++] = x;
}

static void sn_free(Sn *s) {
    free(s->v);
    s->v = NULL;
    s->n = s->cap = 0;
}

/* ---- writer ---- */

typedef struct InlineWr {
    Sema *s;
    Arena *a;
    SciCtx cx;
} InlineWr;

static SexpNode *iw_atom(InlineWr *w, const char *s) {
    return sexp_make_atom(w->a, s);
}

static SexpNode *iw_u64(InlineWr *w, uint64_t v) {
    char buf[24];

    snprintf(buf, sizeof buf, "%llu", (unsigned long long)v);
    return iw_atom(w, buf);
}

static SexpNode *iw_sym(InlineWr *w, Sym sym) {
    const char *p = sym ? intern_str(w->s->in, sym, NULL) : NULL;

    return iw_atom(w, p ? p : "_");
}

static SexpNode *iw_str(InlineWr *w, const char *p, size_t n) {
    if (!p)
        n = 0;
    return sexp_make_string(w->a, p ? p : "", n);
}

static SexpNode *iw_list(InlineWr *w, const char *tag, SexpNode **kids, size_t n) {
    SexpNode **v;
    size_t i;

    for (i = 0; i < n; i++)
        if (!kids[i])
            return NULL;
    v = arena_alloc(w->a, (n + 1) * sizeof *v);
    v[0] = iw_atom(w, tag);
    for (i = 0; i < n; i++)
        v[i + 1] = kids[i];
    return sexp_make_list(w->a, v, n + 1);
}

static SexpNode *iw_tag0(InlineWr *w, const char *tag) {
    return iw_list(w, tag, NULL, 0);
}

static SexpNode *iw_tag1(InlineWr *w, const char *tag, SexpNode *a) {
    SexpNode *k[1];

    k[0] = a;
    return iw_list(w, tag, k, 1);
}

static SexpNode *iw_tag2(InlineWr *w, const char *tag, SexpNode *a, SexpNode *b) {
    SexpNode *k[2];

    k[0] = a;
    k[1] = b;
    return iw_list(w, tag, k, 2);
}

static SexpNode *iw_sn_list(InlineWr *w, const char *tag, Sn *sn) {
    SexpNode *x = iw_list(w, tag, sn->v, sn->n);

    sn_free(sn);
    return x;
}

static const char *wr_rel(const HirDef *d) {
    return (d && d->unit) ? sci_module_rel(d->unit->mod) : "";
}

static SexpNode *wr_dref(InlineWr *w, const HirDef *d);

static SexpNode *wr_ty(InlineWr *w, const HirTy *t) {
    return sci_ty_to_sexp(&w->cx, t);
}

/* A named item reference can be a field or a variant: those live in a type's
   member scope, not the unit's, so name the owning type as well. */
static SexpNode *wr_dref(InlineWr *w, const HirDef *d) {
    SexpNode *k[3];

    if (!d)
        return iw_atom(w, "_");
    switch (d->kind) {
    case DK_LOCAL: case DK_PARAM:
        return iw_tag1(w, "local", iw_sym(w, d->name));
    case DK_TPARAM: case DK_CPARAM: case DK_LPARAM:
        return iw_tag1(w, "gparam", iw_sym(w, d->name));
    case DK_LABEL:
        return iw_tag1(w, "label", iw_sym(w, d->name));
    case DK_FIELD: case DK_VARIANT:
        if (d->parent && (d->parent->kind == DK_STRUCT || d->parent->kind == DK_UNION ||
                          d->parent->kind == DK_ENUM)) {
            k[0] = iw_str(w, wr_rel(d), strlen(wr_rel(d)));
            k[1] = iw_sym(w, d->parent->name);
            k[2] = iw_sym(w, d->name);
            return iw_list(w, "mref", k, 3);
        }
        break;
    default:
        break;
    }
    k[0] = iw_str(w, wr_rel(d), strlen(wr_rel(d)));
    k[1] = iw_sym(w, d->name);
    return iw_list(w, "ref", k, 2);
}

static SexpNode *wr_pat(InlineWr *w, const HirPat *p);

static SexpNode *wr_pat_opt(InlineWr *w, const HirPat *p) {
    return p ? wr_pat(w, p) : iw_atom(w, "_");
}

static SexpNode *wr_expr(InlineWr *w, const HirExpr *e);

static SexpNode *wr_expr_opt(InlineWr *w, const HirExpr *e) {
    return e ? wr_expr(w, e) : iw_atom(w, "_");
}

static SexpNode *wr_block(InlineWr *w, const HirBlock *b);

static SexpNode *wr_block_opt(InlineWr *w, const HirBlock *b) {
    return b ? wr_block(w, b) : iw_atom(w, "_");
}

static SexpNode *wr_pat(InlineWr *w, const HirPat *p) {
    Sn sn;
    SexpNode *x;
    uint32_t i;

    if (!p)
        return iw_atom(w, "_");
    switch ((HirPatKind)p->kind) {
    case HP_ERR: return iw_tag0(w, "err");
    case HP_WILD: return iw_tag0(w, "wild");
    case HP_BIND: return iw_tag1(w, "bind", iw_sym(w, p->def ? p->def->name : 0));
    case HP_LIT: return iw_tag1(w, "lit", wr_expr_opt(w, p->lit));
    case HP_CONST: return iw_tag1(w, "const", wr_dref(w, p->def));
    case HP_VARIANT:
        sn_init(&sn);
        sn_push(&sn, wr_dref(w, p->def));
        for (i = 0; i < p->n; i++) {
            x = wr_pat_opt(w, p->kids ? p->kids[i] : NULL);
            if (!x) { sn_free(&sn); return NULL; }
            sn_push(&sn, x);
        }
        x = iw_sn_list(w, "variant", &sn);
        return x;
    case HP_TUPLE:
        sn_init(&sn);
        for (i = 0; i < p->n; i++) {
            x = wr_pat_opt(w, p->kids ? p->kids[i] : NULL);
            if (!x) { sn_free(&sn); return NULL; }
            sn_push(&sn, x);
        }
        return iw_sn_list(w, "tuple", &sn);
    case HP_STRUCT:
        sn_init(&sn);
        sn_push(&sn, wr_dref(w, p->def));
        for (i = 0; i < p->n; i++) {
            SexpNode *f;

            x = wr_pat_opt(w, p->kids ? p->kids[i] : NULL);
            if (!x) { sn_free(&sn); return NULL; }
            f = iw_tag2(w, "field", iw_sym(w, p->fnames ? p->fnames[i] : 0), x);
            sn_push(&sn, f);
        }
        return iw_sn_list(w, "struct", &sn);
    case HP_OR:
        sn_init(&sn);
        for (i = 0; i < p->n; i++) {
            x = wr_pat_opt(w, p->kids ? p->kids[i] : NULL);
            if (!x) { sn_free(&sn); return NULL; }
            sn_push(&sn, x);
        }
        return iw_sn_list(w, "or", &sn);
    case HP_RANGE: {
        SexpNode *k[2];

        k[0] = wr_expr_opt(w, p->lit);
        k[1] = wr_expr_opt(w, p->lit2);
        return iw_list(w, "range", k, 2);
    }
    case HP_REF: {
        SexpNode *k[1];

        k[0] = wr_pat_opt(w, p->n && p->kids ? p->kids[0] : NULL);
        return iw_list(w, "ref", k, 1);
    }
    case HP_OTHER:
        return iw_tag1(w, "other", iw_u64(w, p->ast ? (uint64_t)p->ast->kind : 0));
    default:
        return NULL;
    }
}

static SexpNode *wr_cval(InlineWr *w, const CtVal *v) {
    Sn sn;
    SexpNode *k[3];
    size_t i;
    char buf[32];

    if (!v)
        return iw_tag0(w, "noval");
    switch (v->k) {
    case CV_VOID: return iw_tag0(w, "void");
    case CV_BOOL: return iw_tag1(w, "cbool", iw_atom(w, v->as.b ? "true" : "false"));
    case CV_CHAR: return iw_tag1(w, "cchar", iw_u64(w, v->as.ch));
    case CV_INT:
        if (v->sgn)
            snprintf(buf, sizeof buf, "%lld", (long long)v->as.i);
        else
            snprintf(buf, sizeof buf, "%llu", (unsigned long long)v->as.u);
        k[0] = iw_u64(w, (uint64_t)(v->bits < 0 ? 0 : v->bits));
        k[1] = iw_atom(w, v->sgn ? "true" : "false");
        k[2] = iw_atom(w, buf);
        return iw_list(w, "cint", k, 3);
    case CV_STR: return iw_tag1(w, "cstr", iw_str(w, v->as.s.p, v->as.s.n));
    case CV_BYTES: return iw_tag1(w, "cbytes", iw_str(w, v->as.s.p, v->as.s.n));
    case CV_ARRAY:
    case CV_SLICE:
    case CV_TUPLE:
        sn_init(&sn);
        for (i = 0; i < v->as.arr.n; i++) {
            SexpNode *x = wr_cval(w, &v->as.arr.v[i]);
            if (!x) { sn_free(&sn); return NULL; }
            sn_push(&sn, x);
        }
        return iw_sn_list(w, v->k == CV_ARRAY ? "carray" : (v->k == CV_SLICE ? "cslice" : "ctuple"), &sn);
    case CV_STRUCT:
    case CV_ENUM:
        sn_init(&sn);
        sn_push(&sn, wr_dref(w, (const HirDef *)v->as.agg.def));
        if (v->k == CV_ENUM)
            sn_push(&sn, iw_u64(w, v->as.agg.variant));
        for (i = 0; i < v->as.agg.n; i++) {
            SexpNode *x = wr_cval(w, &v->as.agg.v[i]);
            if (!x) { sn_free(&sn); return NULL; }
            sn_push(&sn, x);
        }
        return iw_sn_list(w, v->k == CV_STRUCT ? "cstruct" : "cenum", &sn);
    case CV_TYPE:
        return iw_tag1(w, "ctype", wr_ty(w, v->as.ty));
    default:
        return NULL;                     /* CV_TOKEN/CV_PROP: not serialisable */
    }
}

static SexpNode *wr_exprs(InlineWr *w, const char *tag, const HirExprs *es) {
    Sn sn;
    uint32_t i;

    sn_init(&sn);
    for (i = 0; es && i < es->n; i++) {
        SexpNode *x = wr_expr(w, es->v[i]);
        if (!x) { sn_free(&sn); return NULL; }
        sn_push(&sn, x);
    }
    return iw_sn_list(w, tag, &sn);
}

static SexpNode *wr_expr(InlineWr *w, const HirExpr *e) {
    SexpNode *k[6];
    Sn sn;
    uint32_t i;

    if (!e)
        return iw_atom(w, "_");
    if (e->kind >= (uint32_t)HK_M3_BASE)
        return NULL;                     /* typed/core node: not built pre-check */
    switch ((HirExprKind)e->kind) {
    case HX_ERR: return iw_tag0(w, "err");
    case HX_NULL: return iw_tag0(w, "null");
    case HX_INT:
        k[0] = iw_u64(w, e->lit.u.i.mag);
        k[1] = iw_u64(w, e->lit.u.i.base);
        k[2] = iw_u64(w, e->lit.u.i.overflow ? 1u : 0u);
        k[3] = iw_sym(w, e->lit.suffix);
        return iw_list(w, "int", k, 4);
    case HX_FLOAT: {
        const char *t = e->lit.u.f.text;
        size_t n = t ? strlen(t) : 0;

        k[0] = iw_str(w, t, n);
        k[1] = iw_sym(w, e->lit.suffix);
        return iw_list(w, "float", k, 2);
    }
    case HX_STR:
        return iw_tag1(w, "str", iw_str(w, (const char *)e->lit.u.s.p, e->lit.u.s.n));
    case HX_CHAR:
        return iw_tag1(w, "char", iw_u64(w, e->lit.u.ch));
    case HX_BOOL:
        return iw_tag1(w, "bool", iw_atom(w, e->lit.u.b ? "true" : "false"));
    case HX_DURATION:
        return iw_tag1(w, "duration", iw_u64(w, e->lit.u.dur_ms));
    case HX_CTBYTES:
        k[0] = iw_tag1(w, "n", iw_u64(w, e->lit.u.s.n));
        k[1] = iw_tag1(w, "bytes", e->lit.u.s.p
                                        ? iw_str(w, (const char *)e->lit.u.s.p, e->lit.u.s.n)
                                        : iw_atom(w, "_"));
        return iw_list(w, "ctbytes", k, 2);
    case HX_CTVAL: {
        SexpNode *cv = wr_cval(w, e->cval);
        if (!cv) return NULL;
        return iw_tag1(w, "ctval", cv);
    }
    case HX_LOCAL:
        return iw_tag1(w, "local", wr_dref(w, e->def));
    case HX_DEF:
        return iw_tag1(w, "def", wr_dref(w, e->def));
    case HX_QUAL:
        k[0] = wr_dref(w, e->def);
        k[1] = wr_dref(w, e->via_alias);
        return iw_list(w, "qual", k, 2);
    case HX_MEMBER:
        k[0] = wr_expr_opt(w, e->a);
        k[1] = iw_sym(w, e->name);
        k[2] = iw_u64(w, e->op);
        k[3] = wr_dref(w, e->def);
        return iw_list(w, "member", k, 4);
    case HX_TYPE:
        return iw_tag1(w, "hxtype", wr_ty(w, e->tyarg));
    case HX_CALL:
        k[0] = wr_expr_opt(w, e->a);
        k[1] = wr_exprs(w, "args", &e->list);
        if (!k[1]) return NULL;
        k[2] = wr_dref(w, e->def);
        return iw_list(w, "call", k, 3);
    case HX_UNARY:
        k[0] = iw_u64(w, e->op);
        k[1] = wr_expr_opt(w, e->a);
        return iw_list(w, "unary", k, 2);
    case HX_BINARY:
        k[0] = iw_u64(w, e->op);
        k[1] = wr_expr_opt(w, e->a);
        k[2] = wr_expr_opt(w, e->b);
        return iw_list(w, "binary", k, 3);
    case HX_CAST:
        k[0] = wr_ty(w, e->tyarg);
        k[1] = wr_expr_opt(w, e->a);
        return iw_list(w, "cast", k, 2);
    case HX_INDEX:
        k[0] = wr_expr_opt(w, e->a);
        k[1] = wr_expr_opt(w, e->b);
        return iw_list(w, "index", k, 2);
    case HX_SLICEOP:
        k[0] = wr_expr_opt(w, e->a);
        k[1] = wr_expr_opt(w, e->b);
        k[2] = wr_expr_opt(w, e->c);
        return iw_list(w, "sliceop", k, 3);
    case HX_BORROW:
        k[0] = iw_u64(w, e->op);
        k[1] = wr_expr_opt(w, e->a);
        return iw_list(w, "borrow", k, 2);
    case HX_DEREF:
        return iw_tag1(w, "deref", wr_expr_opt(w, e->a));
    case HX_OR:
        k[0] = wr_expr_opt(w, e->a);
        k[1] = wr_expr_opt(w, e->b);
        return iw_list(w, "or", k, 2);
    case HX_ORELSE: {
        SexpNode *pat = wr_pat_opt(w, e->ext ? (const HirPat *)e->ext : NULL);

        if (!pat) return NULL;
        k[0] = wr_expr_opt(w, e->a);
        k[1] = wr_expr_opt(w, e->b);
        k[2] = wr_expr_opt(w, e->c);
        k[3] = pat;
        return iw_list(w, "orelse", k, 4);
    }
    case HX_TRY:
        return iw_tag1(w, "try", wr_expr_opt(w, e->a));
    case HX_IF:
        k[0] = wr_expr_opt(w, e->a);
        k[1] = wr_expr_opt(w, e->b);
        k[2] = wr_expr_opt(w, e->c);
        return iw_list(w, "if", k, 3);
    case HX_MATCH: {
        Sn arms;

        k[0] = wr_expr_opt(w, e->a);
        sn_init(&arms);
        for (i = 0; i < e->narms; i++) {
            const HirArm *ar = &e->arms[i];
            SexpNode *a1[3], *arm;

            a1[0] = wr_pat_opt(w, ar->pat);
            a1[1] = wr_expr_opt(w, ar->guard);
            a1[2] = wr_expr_opt(w, ar->body);
            if (!a1[0] || !a1[1] || !a1[2]) { sn_free(&arms); return NULL; }
            arm = iw_list(w, "arm", a1, 3);
            sn_push(&arms, arm);
        }
        k[1] = iw_sn_list(w, "arms", &arms);
        return iw_list(w, "match", k, 2);
    }
    case HX_BLOCK:
        k[0] = iw_u64(w, e->flags2);
        k[1] = wr_block_opt(w, e->block);
        return iw_list(w, "block", k, 2);
    case HX_SIZEOF:
        return iw_tag1(w, "sizeof", wr_ty(w, e->tyarg));
    case HX_ALIGNOF:
        return iw_tag1(w, "alignof", wr_ty(w, e->tyarg));
    case HX_ARRAY:
        return wr_exprs(w, "array", &e->list);
    case HX_TUPLE:
        return wr_exprs(w, "tuple", &e->list);
    case HX_STRUCTLIT:
        sn_init(&sn);
        sn_push(&sn, wr_expr_opt(w, e->a));
        for (i = 0; i < e->list.n; i++) {
            SexpNode *f = iw_tag2(w, "field", iw_sym(w, e->fnames ? e->fnames[i] : 0),
                                  wr_expr_opt(w, e->list.v[i]));
            sn_push(&sn, f);
        }
        return iw_sn_list(w, "structlit", &sn);
    case HX_CLOSURE: {
        Sn ps, caps;

        sn_init(&ps);
        for (i = 0; i < e->params.n; i++) {
            const HirDef *p = e->params.v[i];
            SexpNode *pk[3];

            pk[0] = iw_sym(w, p ? p->name : 0);
            pk[1] = iw_u64(w, p ? (uint64_t)(p->flags & (DF_MUTABLE | DF_REST)) : 0u);
            pk[2] = wr_ty(w, p ? p->as.local.ty : NULL);
            sn_push(&ps, iw_list(w, "p", pk, 3));
        }
        sn_init(&caps);
        for (i = 0; i < e->ncaps; i++) {
            const HirCapture *c = &e->caps[i];
            SexpNode *ck[2];

            ck[0] = wr_dref(w, c->var);
            ck[1] = iw_u64(w, (uint64_t)(uint32_t)c->mode);
            sn_push(&caps, iw_list(w, "cap", ck, 2));
        }
        k[0] = iw_u64(w, e->flags2);
        k[1] = iw_sn_list(w, "params", &ps);
        k[2] = iw_tag1(w, "ret", wr_ty(w, e->ret));
        k[3] = iw_tag1(w, "body", wr_block_opt(w, e->block));
        k[4] = iw_sn_list(w, "caps", &caps);
        k[5] = iw_atom(w, e->caps_written ? "true" : "false");
        return iw_list(w, "closure", k, 6);
    }
    case HX_QUOTE:
        return NULL;                     /* quote AST is comptime-only */
    case HX_OTHER:
        return iw_tag1(w, "other", iw_u64(w, e->other));
    default:
        return NULL;
    }
}

static SexpNode *wr_stmt(InlineWr *w, const HirStmt *st) {
    SexpNode *k[4];

    if (!st)
        return iw_atom(w, "_");
    switch ((HirStmtKind)st->kind) {
    case HS_LET:
        k[0] = wr_pat_opt(w, st->pat);
        k[1] = wr_ty(w, st->ty);
        k[2] = wr_expr_opt(w, st->init);
        if (!k[0]) return NULL;
        return iw_list(w, "let", k, 3);
    case HS_ASSIGN:
        k[0] = iw_u64(w, st->op);
        k[1] = wr_expr_opt(w, st->e);
        k[2] = wr_expr_opt(w, st->init);
        return iw_list(w, "assign", k, 3);
    case HS_EXPR:
        k[0] = wr_expr_opt(w, st->e);
        if (!k[0]) return NULL;
        return iw_list(w, "expr", k, 1);
    case HS_RETURN:
        return iw_tag1(w, "return", wr_expr_opt(w, st->e));
    case HS_IF:
        k[0] = wr_expr_opt(w, st->e);
        if (!k[0]) return NULL;
        k[1] = wr_block_opt(w, st->then);
        k[2] = wr_block_opt(w, st->els);
        return iw_list(w, "if", k, 3);
    case HS_WHILE:
        k[0] = wr_expr_opt(w, st->e);
        if (!k[0]) return NULL;
        k[1] = wr_block_opt(w, st->then);
        return iw_list(w, "while", k, 2);
    case HS_FOR:
        k[0] = st->def ? wr_dref(w, st->def) : iw_atom(w, "_");
        k[1] = wr_expr_opt(w, st->e);
        k[2] = wr_block_opt(w, st->then);
        return iw_list(w, "for", k, 3);
    case HS_MATCH:
        k[0] = wr_expr_opt(w, st->e);
        if (!k[0]) return NULL;
        return iw_list(w, "match", k, 1);
    case HS_BREAK:
        return iw_tag1(w, "break", wr_dref(w, st->def));
    case HS_CONTINUE:
        return iw_tag1(w, "continue", wr_dref(w, st->def));
    case HS_DEFER:
        k[0] = wr_block_opt(w, st->then);
        if (!k[0]) return NULL;
        return iw_list(w, "defer", k, 1);
    case HS_UNSAFE:
        k[0] = wr_block_opt(w, st->then);
        if (!k[0]) return NULL;
        return iw_list(w, "unsafe", k, 1);
    case HS_GOTO:
        return iw_tag1(w, "goto", wr_dref(w, st->def));
    case HS_LABEL:
        k[0] = wr_dref(w, st->def);
        k[1] = wr_block_opt(w, st->then);
        if (!k[1]) return NULL;
        return iw_list(w, "label", k, 2);
    case HS_BLOCK:
        k[0] = iw_u64(w, st->flags2);
        k[1] = wr_block_opt(w, st->then);
        if (!k[1]) return NULL;
        return iw_list(w, "block", k, 2);
    case HS_WHEN_CT:
        return iw_tag0(w, "when-ct");
    case HS_ASM:
    case HS_OTHER:
        k[0] = iw_u64(w, st->ast ? (uint64_t)st->ast->kind : 0u);
        return iw_list(w, "other", k, 1);
    case HS_ITEM:
        return NULL;                     /* nested item: no body form yet */
    default:
        return NULL;
    }
}

static SexpNode *wr_block(InlineWr *w, const HirBlock *b) {
    Sn sn;
    SexpNode *k[2];
    uint32_t i;

    if (!b)
        return iw_atom(w, "_");
    sn_init(&sn);
    for (i = 0; i < b->stmts.n; i++) {
        SexpNode *x = wr_stmt(w, b->stmts.v[i]);

        if (!x) { sn_free(&sn); return NULL; }
        sn_push(&sn, x);
    }
    k[0] = iw_sn_list(w, "stmts", &sn);
    k[1] = iw_tag1(w, "tail", wr_expr_opt(w, b->tail));
    return iw_list(w, "block", k, 2);
}

/* ---- C.5 admissibility (provisional until the proof stage's c5_admissible) ---- */

static bool c5_ty(const Sema *s, const HirTy *t, int depth);
static bool c5_expr(const Sema *s, const HirExpr *e, int depth);
static bool c5_block(const Sema *s, const HirBlock *b, int depth);
static bool c5_stmt(const Sema *s, const HirStmt *st, int depth);
static bool c5_pat(const Sema *s, const HirPat *p, int depth);

static bool c5_float_prim(const char *n) {
    static const char *const bad[] = { "f16", "bf16", "f32", "f64", "c_float", "c_double" };
    size_t i;

    for (i = 0; n && i < sizeof bad / sizeof bad[0]; i++)
        if (strcmp(n, bad[i]) == 0)
            return true;
    return false;
}

static bool c5_ty(const Sema *s, const HirTy *t, int depth) {
    uint32_t i;

    if (!t)
        return true;
    if (depth > 32)
        return false;
    switch (t->kind) {
    case HT_ERR: case HT_HOLE: case HT_TYPEOF: case HT_PROP:
        return false;
    case HT_REFINE:
        return c5_ty(s, t->inner, depth + 1);
    case HT_PARAM: case HT_LIFE:
        return true;
    case HT_ARRAY:
        return c5_ty(s, t->inner, depth + 1) && c5_expr(s, t->len, depth + 1);
    case HT_SLICE:
        return c5_ty(s, t->inner, depth + 1);
    case HT_TUPLE:
        for (i = 0; i < t->args.n; i++)
            if (!c5_ty(s, t->args.v[i], depth + 1))
                return false;
        return true;
    case HT_RESULT:
        return c5_ty(s, t->inner, depth + 1) && c5_ty(s, t->inner2, depth + 1);
    case HT_CONST:
        return c5_ty(s, t->inner, depth + 1);
    case HT_FN:
        return false;                    /* function-valued types are Q151-only */
    case HT_VALUE:
        return c5_expr(s, t->expr, depth + 1);
    case HT_NAME: {
        const HirDef *d = t->def;
        const char *nm = d && d->name && s ? intern_str(s->in, d->name, NULL) : NULL;

        if (!d) {
            if (t->inner || t->args.n) {
                if (!c5_ty(s, t->inner, depth + 1))
                    return false;
                for (i = 0; i < t->args.n; i++)
                    if (!c5_ty(s, t->args.v[i], depth + 1))
                        return false;
                return false;            /* unresolved head: conservative */
            }
            return false;
        }
        switch (d->kind) {
        case DK_PRIM:
            return !c5_float_prim(nm);
        case DK_CTOR:
            if (!nm || (strcmp(nm, "ref") != 0 && strcmp(nm, "slice") != 0))
                return false;
            if (!c5_ty(s, t->inner, depth + 1))
                return false;
            for (i = 0; i < t->args.n; i++)
                if (!c5_ty(s, t->args.v[i], depth + 1))
                    return false;
            return true;
        case DK_STRUCT:
            for (i = 0; i < d->as.agg.fields.n; i++)
                if (!c5_ty(s, d->as.agg.fields.v[i] ? d->as.agg.fields.v[i]->as.field.ty : NULL,
                           depth + 1))
                    return false;
            for (i = 0; i < t->args.n; i++)
                if (!c5_ty(s, t->args.v[i], depth + 1))
                    return false;
            return true;
        case DK_ENUM:
            for (i = 0; i < d->as.en.variants.n; i++) {
                const HirDef *v = d->as.en.variants.v[i];
                uint32_t k;

                for (k = 0; v && k < v->as.variant.payload.n; k++)
                    if (!c5_ty(s, v->as.variant.payload.v[k], depth + 1))
                        return false;
            }
            for (i = 0; i < t->args.n; i++)
                if (!c5_ty(s, t->args.v[i], depth + 1))
                    return false;
            return true;
        case DK_ALIAS:
            return c5_ty(s, d->as.alias.target, depth + 1);
        default:
            return false;                /* union, req, dyn, fn, foreign,... */
        }
    }
    default:
        return false;
    }
}

static bool c5_pat(const Sema *s, const HirPat *p, int depth) {
    uint32_t i;

    if (!p)
        return true;
    if (depth > 32)
        return false;
    switch ((HirPatKind)p->kind) {
    case HP_WILD: case HP_BIND:
        return true;
    case HP_LIT:
        return c5_expr(s, p->lit, depth + 1);
    case HP_CONST: case HP_VARIANT: case HP_STRUCT:
        if (p->def && (p->def->flags & (DF_UNSAFE | DF_FOREIGN | DF_DIVERGES)))
            return false;
        break;
    case HP_ERR: case HP_OTHER:
        return false;
    default:
        break;
    }
    for (i = 0; i < p->n; i++)
        if (!c5_pat(s, p->kids ? p->kids[i] : NULL, depth + 1))
            return false;
    if (p->kind == HP_RANGE) {
        if (!c5_expr(s, p->lit, depth + 1) || !c5_expr(s, p->lit2, depth + 1))
            return false;
    }
    return true;
}

static bool c5_def_ok(const Sema *s, const HirDef *d, int depth) {
    if (!d)
        return true;
    if (d->flags & (DF_UNSAFE | DF_FOREIGN | DF_DIVERGES))
        return false;
    switch (d->kind) {
    case DK_VAR:
        return false;                    /* a `var` global */
    case DK_FOREIGN_FN: case DK_FOREIGN_TYPE:
    case DK_UNION: case DK_REQ: case DK_SATISFY:
        return false;
    case DK_CONST:
        return c5_expr(s, d->as.cnst.init, depth + 1);
    default:
        return true;
    }
}

static bool c5_expr(const Sema *s, const HirExpr *e, int depth) {
    uint32_t i;

    if (!e)
        return true;
    if (depth > 96)
        return false;
    if (e->flags2 & (uint32_t)F2_NEEDS_UNSAFE)
        return false;
    if (e->kind >= (uint32_t)HK_M3_BASE)
        return false;
    switch ((HirExprKind)e->kind) {
    case HX_ERR: case HX_QUOTE: case HX_FLOAT:
        return false;
    case HX_LOCAL: case HX_DEF: case HX_QUAL:
        if (!c5_def_ok(s, e->def, depth + 1))
            return false;
        if (e->kind == HX_QUAL && e->a && !c5_expr(s, e->a, depth + 1))
            return false;
        if (e->via_alias && !c5_def_ok(s, e->via_alias, depth + 1))
            return false;
        return true;
    case HX_CAST:
        return c5_ty(s, e->tyarg, depth + 1) && c5_expr(s, e->a, depth + 1);
    case HX_TYPE:
        return c5_ty(s, e->tyarg, depth + 1);
    case HX_SIZEOF: case HX_ALIGNOF:
        return true;                     /* C.5: pure and admissible (Q146) */
    case HX_CLOSURE:
        return false;                    /* function values are Q151-limited */
    case HX_CTVAL:
        return true;
    case HX_OTHER:
        return false;
    default:
        break;
    }
    if (!c5_expr(s, e->a, depth + 1) || !c5_expr(s, e->b, depth + 1) ||
        !c5_expr(s, e->c, depth + 1))
        return false;
    for (i = 0; i < e->list.n; i++)
        if (!c5_expr(s, e->list.v[i], depth + 1))
            return false;
    for (i = 0; i < e->narms; i++) {
        const HirArm *ar = &e->arms[i];

        if (!c5_pat(s, ar->pat, depth + 1) || !c5_expr(s, ar->guard, depth + 1) ||
            !c5_expr(s, ar->body, depth + 1))
            return false;
    }
    if (e->kind == HX_BLOCK || e->kind == HX_CLOSURE) {
        if (e->flags2 & (uint32_t)F2_UNSAFE_BLOCK)
            return false;
        if (!c5_block(s, e->block, depth + 1))
            return false;
    }
    if (e->kind == HX_MEMBER && !c5_def_ok(s, e->def, depth + 1))
        return false;
    return true;
}

static bool c5_block(const Sema *s, const HirBlock *b, int depth) {
    uint32_t i;

    if (!b)
        return true;
    if (depth > 96)
        return false;
    for (i = 0; i < b->stmts.n; i++)
        if (!c5_stmt(s, b->stmts.v[i], depth + 1))
            return false;
    return c5_expr(s, b->tail, depth + 1);
}

static bool c5_stmt(const Sema *s, const HirStmt *st, int depth) {
    if (!st)
        return true;
    if (depth > 96)
        return false;
    if (st->flags2 & (uint32_t)F2_UNSAFE_BLOCK)
        return false;
    switch ((HirStmtKind)st->kind) {
    case HS_UNSAFE: case HS_WHEN_CT: case HS_ASM: case HS_OTHER: case HS_ITEM:
        return false;
    case HS_EXPR: case HS_RETURN: case HS_GOTO: case HS_BREAK: case HS_CONTINUE:
        return c5_expr(s, st->e, depth + 1);
    case HS_ASSIGN:
        return c5_expr(s, st->e, depth + 1) && c5_expr(s, st->init, depth + 1);
    case HS_LET:
        return c5_pat(s, st->pat, depth + 1) && c5_ty(s, st->ty, depth + 1) &&
               c5_expr(s, st->init, depth + 1);
    case HS_IF:
        return c5_expr(s, st->e, depth + 1) && c5_block(s, st->then, depth + 1) &&
               c5_block(s, st->els, depth + 1);
    case HS_WHILE:
        return c5_expr(s, st->e, depth + 1) && c5_block(s, st->then, depth + 1);
    case HS_FOR:
        if (st->init || st->step)
            return c5_stmt(s, (const HirStmt *)(const void *)st->init, depth + 1) &&
                   c5_expr(s, st->e, depth + 1) && c5_stmt(s, st->step, depth + 1) &&
                   c5_block(s, st->then, depth + 1);
        return c5_expr(s, st->e, depth + 1) && c5_block(s, st->then, depth + 1);
    case HS_MATCH:
        return c5_expr(s, st->e, depth + 1);
    case HS_DEFER: case HS_BLOCK: case HS_LABEL:
        return c5_block(s, st->then, depth + 1);
    default:
        return false;
    }
}

/* Provisional structural C.5-admissibility of a non-generic exported
   function: signature types and body (rules.md C.5). the proof stage's `c5_admissible`
   replaces this predicate once the proof checker lands. */
static bool c5_admissible(Sema *s, const HirDef *d) {
    uint32_t i;

    if (!s || !d)
        return false;
    if (d->flags & (DF_UNSAFE | DF_FOREIGN | DF_DIVERGES | DF_INTRINSIC))
        return false;
    if (!d->as.fn.body)
        return false;
    for (i = 0; i < d->as.fn.params.n; i++) {
        const HirDef *p = d->as.fn.params.v[i];

        if (!p)
            continue;
        if (p->kind == DK_TPARAM || p->kind == DK_CPARAM || p->kind == DK_LPARAM)
            return false;
        if (!c5_ty(s, p->as.local.ty, 0))
            return false;
    }
    if (!c5_ty(s, d->as.fn.ret, 0))
        return false;
    return c5_block(s, d->as.fn.body, 0);
}

static bool fn_is_generic(const HirDef *d) {
    uint32_t i;

    if (!d)
        return false;
    if (d->as.fn.gen.params.n)
        return true;
    for (i = 0; i < d->as.fn.params.n; i++) {
        const HirDef *p = d->as.fn.params.v[i];

        if (p && (p->kind == DK_TPARAM || p->kind == DK_CPARAM || p->kind == DK_LPARAM))
            return true;
    }
    return false;
}

bool iface_inline_exported(Sema *s, const HirDef *d) {
    if (!s || !d)
        return false;
    if (d->kind != DK_FN && d->kind != DK_METHOD)
        return false;
    if (!(d->flags & DF_PUB) || !d->as.fn.body)
        return false;
    if (d->attrs.flags & PA_INLINE)
        return true;
    if (fn_is_generic(d))
        return true;
    return c5_admissible(s, d);
}

static const HirDef *fn_self_head(Sema *s, const HirDef *d) {
    HirDef *td;

    if (d->as.fn.self_ty)
        return d->as.fn.self_ty;
    if (d->kind != DK_METHOD || !d->ast || d->ast->kind != NK_FN || !d->ast->a ||
        d->ast->a->kind != NK_TYPE_HEAD)
        return NULL;
    td = d->unit && d->unit->scope ? scope_member(d->unit->scope, d->ast->a->name) : NULL;
    if (!td)
        td = prelude_prim(s, d->ast->a->name);
    return td;
}

/* ---- the write callback ---- */

int iface_inline_write(Sema *s, const HirUnit *u, Sb *out) {
    Arena *a;
    InlineWr w;
    Sn recs;
    uint32_t i;

    if (!s || !u || !out)
        return 1;
    a = arena_new();
    memset(&w, 0, sizeof w);
    w.s = s;
    w.a = a;
    w.cx.s = s;
    w.cx.a = a;
    w.cx.mod = u->mod;
    sn_init(&recs);
    for (i = 0; i < u->items.n; i++) {
        HirDef *d = u->items.v[i];
        SexpNode *kids[4], *body;
        size_t nk = 0;

        if (!iface_inline_exported(s, d))
            continue;
        body = wr_block(&w, d->as.fn.body);
        if (!body)
            continue;                    /* unsupported node: omit this record */
        kids[nk++] = iw_str(&w, wr_rel(d), strlen(wr_rel(d)));
        kids[nk++] = iw_sym(&w, d->name);
        if (d->kind == DK_METHOD) {
            const HirDef *self = fn_self_head(s, d);

            if (self)
                kids[nk++] = iw_tag1(&w, "self", iw_sym(&w, self->name));
        }
        kids[nk++] = iw_tag1(&w, "body", body);
        sn_push(&recs, iw_list(&w, d->kind == DK_METHOD ? "method" : "fn", kids, nk));
    }
    if (recs.n) {
        SexpNode **v = arena_alloc(a, (recs.n + 1) * sizeof *v);
        SexpNode *form;

        v[0] = iw_atom(&w, "@" SCI_SECTION_INLINE);
        for (i = 0; i < (uint32_t)recs.n; i++)
            v[i + 1] = recs.v[i];
        form = sexp_make_list(a, v, recs.n + 1);
        sexp_write(out, form);
        sb_putc(out, '\n');
    }
    sn_free(&recs);
    arena_free(a);
    return 0;
}

/* ---- the read path ---- */

/* Records read from an imported interface. `sci_read` dispatches a
   registered section before `exports_from_sci` builds the stubs and passes
   Module = NULL, so the callback validates the section and queues each record
   here (the queue lives in the Sema arena, reachable through
   Sema.iface_inline). `iface_inline_attach` materialises a record's body in
   the Sema arena and links it onto the exported stub; the queue therefore
   dies with its Sema. */
typedef struct InlinePending {
    const char *rel;          /* the record's REL: defining unit's display path */
    Sym name;                 /* exported item name */
    bool method;              /* (method...) rather than (fn...) */
    const SexpNode *body;     /* the BODY form inside (body...) */
    bool done;                /* attached (or skipped) already */
} InlinePending;

typedef struct IfaceInlineQ {
    InlinePending *v;
    uint32_t n, cap;
} IfaceInlineQ;

typedef struct RdLabel { Sym name; HirDef *def; } RdLabel;

/* Reader context. `names` is false while validating a section at read time
   (Module == NULL, no stubs yet): the codec walks and checks the whole record
   without resolving a single name. A second pass with `names` true, on the
   stub of the exported item, materialises the HIR. */
typedef struct Rd {
    Sema *s;
    SciCtx cx;
    HirUnit *unit;            /* unit new locals belong to (NULL while validating) */
    HirScope *sc;             /* current lexical scope */
    bool names;               /* resolve names (build) vs validate only */
    bool bad;                 /* the record is malformed */
    RdLabel *labels;
    uint32_t nlabels, caplabels;
} Rd;

static HirDef *rd_dref(Rd *r, int d, const SexpNode *n);
static HirTy *rd_ty(Rd *r, int d, const SexpNode *n);
static HirExpr *rd_expr(Rd *r, int d, const SexpNode *n);
static HirPat *rd_pat(Rd *r, int d, const SexpNode *n);
static HirBlock *rd_block(Rd *r, int d, const SexpNode *n);
static HirStmt *rd_stmt(Rd *r, int d, const SexpNode *n);
static const CtVal *rd_cval(Rd *r, int d, const SexpNode *n);

static Pos rd_pos(const SexpNode *n) {
    return (Pos){ 0, n ? n->off : 0 };
}

static bool rd_is_null(const SexpNode *n) {
    return sexp_is_atom(n, "_");
}

static bool rd_is_list(const SexpNode *n, const char *tag) {
    return n && n->kind == SEXP_LIST && sexp_is_atom(sexp_head(n), tag);
}

static bool rd_nargs(Rd *r, const SexpNode *n, size_t args) {
    if (sexp_child_count(n) != args + 1) {
        r->bad = true;
        return false;
    }
    return true;
}

static uint64_t rd_u64(Rd *r, const SexpNode *n) {
    uint64_t v = 0;

    if (!sexp_u64(n, &v)) {
        r->bad = true;
        return 0;
    }
    return v;
}

static bool rd_bool(Rd *r, const SexpNode *n) {
    if (sexp_is_atom(n, "true"))
        return true;
    if (sexp_is_atom(n, "false"))
        return false;
    r->bad = true;
    return false;
}

static Sym rd_sym(Rd *r, const SexpNode *n) {
    const char *p;
    size_t len = 0;

    if (!n || n->kind != SEXP_ATOM || !(p = sexp_atom_text(n, &len))) {
        r->bad = true;
        return 0;
    }
    if (len == 1 && p[0] == '_')
        return 0;
    return intern(r->s->in, p, len);
}

static const char *rd_str(Rd *r, const SexpNode *n, size_t *len) {
    const char *p = sexp_str_data(n, len);

    if (!p) {
        r->bad = true;
        return NULL;
    }
    return p;
}

static HirTy *rd_ty(Rd *r, int d, const SexpNode *n) {
    static const char *const heads[] = {
        "err", "hole", "prim", "ctor", "name", "anon", "array", "slice",
        "tuple", "fn", "result", "const", "param", "life", "value", "typeof",
    };
    const SexpNode *h;
    size_t i;

    if (r->bad || rd_is_null(n))
        return NULL;
    if (d > 128 || n->kind != SEXP_LIST || !(h = sexp_head(n)) ||
        h->kind != SEXP_ATOM) {
        r->bad = true;
        return NULL;
    }
    for (i = 0; i < sizeof heads / sizeof heads[0]; i++)
        if (strcmp(h->text, heads[i]) == 0)
            return sci_ty_from_sexp(&r->cx, n);
    r->bad = true;
    return NULL;
}

static HirScope *rd_def_members(const HirDef *p) {
    if (!p)
        return NULL;
    if (p->kind == DK_STRUCT || p->kind == DK_UNION)
        return p->as.agg.members;
    if (p->kind == DK_ENUM)
        return p->as.en.members;
    return NULL;
}

static HirDef *rd_label(Rd *r, Sym name) {
    uint32_t i, cap;
    RdLabel *v;
    HirDef *d;

    for (i = 0; i < r->nlabels; i++)
        if (r->labels[i].name == name)
            return r->labels[i].def;
    d = hdef_new(r->s, DK_LABEL, name, (Pos){ 0, 0 }, r->unit);
    if (r->sc)
        (void)scope_declare(r->sc, d);
    if (r->nlabels == r->caplabels) {
        cap = r->caplabels ? r->caplabels * 2 : 4;
        v = arena_alloc(r->s->arena, cap * sizeof *v);
        if (r->nlabels)
            memcpy(v, r->labels, r->nlabels * sizeof *v);
        r->labels = v;
        r->caplabels = cap;
    }
    r->labels[r->nlabels].name = name;
    r->labels[r->nlabels].def = d;
    r->nlabels++;
    return d;
}

static HirDef *rd_dref(Rd *r, int d, const SexpNode *n) {
    Sym name;
    HirDef *x;

    if (r->bad || rd_is_null(n))
        return NULL;
    if (d > 64 || n->kind != SEXP_LIST || !n->kids || n->kids->kind != SEXP_ATOM) {
        r->bad = true;
        return NULL;
    }
    if (sexp_is_atom(n->kids, "local")) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        name = rd_sym(r, sexp_child(n, 1));
        if (r->bad || !name || !r->names)
            return NULL;
        x = scope_lookup(r->sc, name, 0, UINT32_MAX);
        if (!x)
            r->bad = true;
        return x;
    }
    if (sexp_is_atom(n->kids, "gparam")) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        name = rd_sym(r, sexp_child(n, 1));
        if (r->bad || !name || !r->names)
            return NULL;
        x = scope_member(r->cx.params, name);
        if (!x)
            x = scope_lookup(r->sc, name, 0, UINT32_MAX);
        if (!x)
            r->bad = true;
        return x;
    }
    if (sexp_is_atom(n->kids, "label")) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        name = rd_sym(r, sexp_child(n, 1));
        if (r->bad || !name || !r->names)
            return NULL;
        return rd_label(r, name);
    }
    if (sexp_is_atom(n->kids, "ref")) {
        size_t rl = 0;
        const char *rel;

        if (!rd_nargs(r, n, 2))
            return NULL;
        rel = rd_str(r, sexp_child(n, 1), &rl);
        name = rd_sym(r, sexp_child(n, 2));
        if (r->bad || !name || !r->names)
            return NULL;
        x = sci_resolve_name(&r->cx, rel, name);
        if (!x)
            r->bad = true;
        return x;
    }
    if (sexp_is_atom(n->kids, "mref")) {
        size_t rl = 0;
        const char *rel;
        Sym parent;
        const HirDef *pd;

        if (!rd_nargs(r, n, 3))
            return NULL;
        rel = rd_str(r, sexp_child(n, 1), &rl);
        parent = rd_sym(r, sexp_child(n, 2));
        name = rd_sym(r, sexp_child(n, 3));
        if (r->bad || !parent || !name || !r->names)
            return NULL;
        pd = sci_resolve_name(&r->cx, rel, parent);
        x = pd ? scope_member(rd_def_members(pd), name) : NULL;
        if (!x)
            x = sci_resolve_name(&r->cx, rel, name);
        if (!x)
            r->bad = true;
        return x;
    }
    r->bad = true;
    return NULL;
}

static CtVal *rd_new_cval(Rd *r, CtKind k) {
    CtVal *v = arena_alloc(r->s->arena, sizeof *v);

    memset(v, 0, sizeof *v);
    v->k = k;
    return v;
}

static const CtVal *rd_cval(Rd *r, int d, const SexpNode *n) {
    const char *tag;
    uint32_t i, cnt;

    if (r->bad || rd_is_null(n))
        return NULL;
    if (d > 200 || n->kind != SEXP_LIST || !n->kids || n->kids->kind != SEXP_ATOM) {
        r->bad = true;
        return NULL;
    }
    tag = n->kids->text;
    if (strcmp(tag, "noval") == 0) {
        (void)rd_nargs(r, n, 0);
        return NULL;
    }
    if (strcmp(tag, "void") == 0)
        return rd_nargs(r, n, 0) ? rd_new_cval(r, CV_VOID) : NULL;
    if (strcmp(tag, "cbool") == 0) {
        CtVal *v;

        if (!rd_nargs(r, n, 1))
            return NULL;
        v = rd_new_cval(r, CV_BOOL);
        v->as.b = rd_bool(r, sexp_child(n, 1));
        return r->bad ? NULL : v;
    }
    if (strcmp(tag, "cchar") == 0) {
        CtVal *v;

        if (!rd_nargs(r, n, 1))
            return NULL;
        v = rd_new_cval(r, CV_CHAR);
        v->as.ch = (uint32_t)rd_u64(r, sexp_child(n, 1));
        return r->bad ? NULL : v;
    }
    if (strcmp(tag, "cint") == 0) {
        const SexpNode *val = sexp_child(n, 3);
        CtVal *v;
        uint64_t bits;
        bool sgn;

        if (!rd_nargs(r, n, 3))
            return NULL;
        bits = rd_u64(r, sexp_child(n, 1));
        sgn = rd_bool(r, sexp_child(n, 2));
        if (r->bad || !val || val->kind != SEXP_ATOM) {
            r->bad = true;
            return NULL;
        }
        v = rd_new_cval(r, CV_INT);
        v->bits = (int8_t)bits;
        v->sgn = sgn;
        if (sgn)
            v->as.i = strtoll(val->text, NULL, 10);
        else
            v->as.u = strtoull(val->text, NULL, 10);
        return v;
    }
    if (strcmp(tag, "cstr") == 0 || strcmp(tag, "cbytes") == 0) {
        size_t len = 0;
        const char *p;
        CtVal *v;

        if (!rd_nargs(r, n, 1))
            return NULL;
        p = rd_str(r, sexp_child(n, 1), &len);
        if (r->bad)
            return NULL;
        v = rd_new_cval(r, strcmp(tag, "cstr") == 0 ? CV_STR : CV_BYTES);
        v->as.s.p = p;
        v->as.s.n = len;
        return v;
    }
    if (strcmp(tag, "carray") == 0 || strcmp(tag, "cslice") == 0 ||
        strcmp(tag, "ctuple") == 0) {
        CtKind k = strcmp(tag, "carray") == 0 ? CV_ARRAY
                   : (strcmp(tag, "cslice") == 0 ? CV_SLICE : CV_TUPLE);
        CtVal *v = rd_new_cval(r, k);
        CtVal *items;

        cnt = (uint32_t)(sexp_child_count(n) - 1);
        if (!cnt)
            return v;
        items = arena_alloc(r->s->arena, cnt * sizeof *items);
        for (i = 0; i < cnt; i++) {
            const CtVal *x = rd_cval(r, d + 1, sexp_child(n, i + 1));

            if (r->bad || !x) {
                r->bad = true;
                return NULL;
            }
            items[i] = *x;
        }
        v->as.arr.v = items;
        v->as.arr.n = cnt;
        return v;
    }
    if (strcmp(tag, "cstruct") == 0 || strcmp(tag, "cenum") == 0) {
        bool en = strcmp(tag, "cenum") == 0;
        CtVal *v = rd_new_cval(r, en ? CV_ENUM : CV_STRUCT);
        const HirDef *def = rd_dref(r, d + 1, sexp_child(n, 1));
        uint32_t first = en ? 3 : 2;
        CtVal *items;

        if (r->bad)
            return NULL;
        v->as.agg.def = def;
        if (en)
            v->as.agg.variant = (uint32_t)rd_u64(r, sexp_child(n, 2));
        cnt = (uint32_t)(sexp_child_count(n) - first);
        if (!cnt)
            return v;
        items = arena_alloc(r->s->arena, cnt * sizeof *items);
        for (i = 0; i < cnt; i++) {
            const CtVal *x = rd_cval(r, d + 1, sexp_child(n, first + i));

            if (r->bad || !x) {
                r->bad = true;
                return NULL;
            }
            items[i] = *x;
        }
        v->as.agg.v = items;
        v->as.agg.n = cnt;
        return v;
    }
    if (strcmp(tag, "ctype") == 0) {
        CtVal *v;

        if (!rd_nargs(r, n, 1))
            return NULL;
        v = rd_new_cval(r, CV_TYPE);
        v->as.ty = rd_ty(r, d + 1, sexp_child(n, 1));
        return r->bad ? NULL : v;
    }
    r->bad = true;
    return NULL;
}

static HirPat *rd_pat(Rd *r, int d, const SexpNode *n) {
    HirPat *p;
    const char *tag;
    uint32_t i, cnt;

    if (r->bad || rd_is_null(n))
        return NULL;
    if (d > 256 || n->kind != SEXP_LIST || !n->kids || n->kids->kind != SEXP_ATOM) {
        r->bad = true;
        return NULL;
    }
    tag = n->kids->text;
    p = arena_alloc(r->s->arena, sizeof *p);
    memset(p, 0, sizeof *p);
    p->pos = rd_pos(n);
    if (strcmp(tag, "err") == 0) {
        if (!rd_nargs(r, n, 0))
            return NULL;
        p->kind = HP_ERR;
        return p;
    }
    if (strcmp(tag, "wild") == 0) {
        if (!rd_nargs(r, n, 0))
            return NULL;
        p->kind = HP_WILD;
        return p;
    }
    if (strcmp(tag, "bind") == 0) {
        Sym name;

        if (!rd_nargs(r, n, 1))
            return NULL;
        name = rd_sym(r, sexp_child(n, 1));
        if (r->bad)
            return NULL;
        p->kind = HP_BIND;
        if (name) {
            HirDef *ld = hdef_new(r->s, DK_LOCAL, name, rd_pos(n), r->unit);

            p->def = ld;
            if (r->sc)
                (void)scope_declare(r->sc, ld);
        }
        return p;
    }
    if (strcmp(tag, "lit") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        p->kind = HP_LIT;
        p->lit = rd_expr(r, d + 1, sexp_child(n, 1));
        return r->bad ? NULL : p;
    }
    if (strcmp(tag, "const") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        p->kind = HP_CONST;
        p->def = rd_dref(r, d + 1, sexp_child(n, 1));
        return r->bad ? NULL : p;
    }
    if (strcmp(tag, "variant") == 0) {
        p->kind = HP_VARIANT;
        p->def = rd_dref(r, d + 1, sexp_child(n, 1));
        if (r->bad)
            return NULL;
        cnt = (uint32_t)(sexp_child_count(n) - 2);
        if (cnt)
            p->kids = arena_alloc(r->s->arena, cnt * sizeof *p->kids);
        for (i = 0; i < cnt; i++) {
            HirPat *kid = rd_pat(r, d + 1, sexp_child(n, i + 2));

            if (r->bad) {
                p->kids = NULL;
                return NULL;
            }
            p->kids[p->n++] = kid;
        }
        return p;
    }
    if (strcmp(tag, "tuple") == 0 || strcmp(tag, "or") == 0) {
        p->kind = strcmp(tag, "tuple") == 0 ? HP_TUPLE : HP_OR;
        cnt = (uint32_t)(sexp_child_count(n) - 1);
        if (cnt)
            p->kids = arena_alloc(r->s->arena, cnt * sizeof *p->kids);
        for (i = 0; i < cnt; i++) {
            HirPat *kid = rd_pat(r, d + 1, sexp_child(n, i + 1));

            if (r->bad) {
                p->kids = NULL;
                return NULL;
            }
            p->kids[p->n++] = kid;
        }
        return p;
    }
    if (strcmp(tag, "struct") == 0) {
        p->kind = HP_STRUCT;
        p->def = rd_dref(r, d + 1, sexp_child(n, 1));
        if (r->bad)
            return NULL;
        cnt = (uint32_t)(sexp_child_count(n) - 2);
        if (cnt) {
            p->kids = arena_alloc(r->s->arena, cnt * sizeof *p->kids);
            p->fnames = arena_alloc(r->s->arena, cnt * sizeof *p->fnames);
        }
        for (i = 0; i < cnt; i++) {
            const SexpNode *f = sexp_child(n, i + 2);
            Sym fn;
            HirPat *kid;

            if (!rd_is_list(f, "field") || !rd_nargs(r, f, 2)) {
                r->bad = true;
                return NULL;
            }
            fn = rd_sym(r, sexp_child(f, 1));
            kid = rd_pat(r, d + 1, sexp_child(f, 2));
            if (r->bad) {
                p->kids = NULL;
                return NULL;
            }
            p->fnames[p->n] = fn;
            p->kids[p->n] = kid;
            p->n++;
        }
        return p;
    }
    if (strcmp(tag, "range") == 0) {
        if (!rd_nargs(r, n, 2))
            return NULL;
        p->kind = HP_RANGE;
        p->lit = rd_expr(r, d + 1, sexp_child(n, 1));
        p->lit2 = rd_expr(r, d + 1, sexp_child(n, 2));
        return r->bad ? NULL : p;
    }
    if (strcmp(tag, "ref") == 0) {
        HirPat *kid;

        if (!rd_nargs(r, n, 1))
            return NULL;
        p->kind = HP_REF;
        kid = rd_pat(r, d + 1, sexp_child(n, 1));
        if (r->bad)
            return NULL;
        p->kids = arena_alloc(r->s->arena, sizeof *p->kids);
        p->kids[0] = kid;
        p->n = 1;
        return p;
    }
    if (strcmp(tag, "other") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        p->kind = HP_OTHER;
        p->flags2 = (uint32_t)rd_u64(r, sexp_child(n, 1));
        return r->bad ? NULL : p;
    }
    r->bad = true;
    return NULL;
}

static HirExpr *rd_expr(Rd *r, int d, const SexpNode *n) {
    HirExpr *e;
    const char *tag;
    uint32_t i, cnt;

    if (r->bad || rd_is_null(n))
        return NULL;
    if (d > 256 || n->kind != SEXP_LIST || !n->kids || n->kids->kind != SEXP_ATOM) {
        r->bad = true;
        return NULL;
    }
    tag = n->kids->text;
    if (strcmp(tag, "err") == 0) {
        if (!rd_nargs(r, n, 0))
            return NULL;
        return hexpr_new(r->s, HX_ERR, rd_pos(n));
    }
    if (strcmp(tag, "null") == 0) {
        if (!rd_nargs(r, n, 0))
            return NULL;
        return hexpr_new(r->s, HX_NULL, rd_pos(n));
    }
    if (strcmp(tag, "int") == 0) {
        if (!rd_nargs(r, n, 4))
            return NULL;
        e = hexpr_new(r->s, HX_INT, rd_pos(n));
        e->lit.u.i.mag = rd_u64(r, sexp_child(n, 1));
        e->lit.u.i.base = (uint8_t)rd_u64(r, sexp_child(n, 2));
        e->lit.u.i.overflow = rd_u64(r, sexp_child(n, 3)) != 0;
        e->lit.suffix = rd_sym(r, sexp_child(n, 4));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "float") == 0) {
        size_t len = 0;

        if (!rd_nargs(r, n, 2))
            return NULL;
        e = hexpr_new(r->s, HX_FLOAT, rd_pos(n));
        e->lit.u.f.text = rd_str(r, sexp_child(n, 1), &len);
        e->lit.suffix = rd_sym(r, sexp_child(n, 2));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "str") == 0) {
        size_t len = 0;
        const char *p;

        if (!rd_nargs(r, n, 1))
            return NULL;
        p = rd_str(r, sexp_child(n, 1), &len);
        if (r->bad)
            return NULL;
        e = hexpr_new(r->s, HX_STR, rd_pos(n));
        e->lit.u.s.p = (const uint8_t *)p;
        e->lit.u.s.n = len;
        return e;
    }
    if (strcmp(tag, "char") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        e = hexpr_new(r->s, HX_CHAR, rd_pos(n));
        e->lit.u.ch = (uint32_t)rd_u64(r, sexp_child(n, 1));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "bool") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        e = hexpr_new(r->s, HX_BOOL, rd_pos(n));
        e->lit.u.b = rd_bool(r, sexp_child(n, 1));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "duration") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        e = hexpr_new(r->s, HX_DURATION, rd_pos(n));
        e->lit.u.dur_ms = rd_u64(r, sexp_child(n, 1));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "ctbytes") == 0) {
        const SexpNode *nn = sexp_child(n, 1), *by = sexp_child(n, 2);
        uint64_t len = 0;
        const uint8_t *p = NULL;

        if (!rd_nargs(r, n, 2) || !rd_is_list(nn, "n") || !rd_nargs(r, nn, 1) ||
            !rd_is_list(by, "bytes") || !rd_nargs(r, by, 1))
            return NULL;
        len = rd_u64(r, sexp_child(nn, 1));
        if (!rd_is_null(sexp_child(by, 1))) {
            size_t sl = 0;
            const char *sp = rd_str(r, sexp_child(by, 1), &sl);

            p = (const uint8_t *)sp;
        }
        if (r->bad)
            return NULL;
        e = hexpr_new(r->s, HX_CTBYTES, rd_pos(n));
        e->lit.u.s.p = p;
        e->lit.u.s.n = (size_t)len;
        return e;
    }
    if (strcmp(tag, "ctval") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        e = hexpr_new(r->s, HX_CTVAL, rd_pos(n));
        e->cval = rd_cval(r, d + 1, sexp_child(n, 1));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "local") == 0 || strcmp(tag, "def") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        e = hexpr_new(r->s, tag[0] == 'l' ? HX_LOCAL : HX_DEF, rd_pos(n));
        e->def = rd_dref(r, d + 1, sexp_child(n, 1));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "qual") == 0) {
        if (!rd_nargs(r, n, 2))
            return NULL;
        e = hexpr_new(r->s, HX_QUAL, rd_pos(n));
        e->def = rd_dref(r, d + 1, sexp_child(n, 1));
        e->via_alias = rd_dref(r, d + 1, sexp_child(n, 2));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "member") == 0) {
        if (!rd_nargs(r, n, 4))
            return NULL;
        e = hexpr_new(r->s, HX_MEMBER, rd_pos(n));
        e->a = rd_expr(r, d + 1, sexp_child(n, 1));
        e->name = rd_sym(r, sexp_child(n, 2));
        e->op = (uint32_t)rd_u64(r, sexp_child(n, 3));
        e->def = rd_dref(r, d + 1, sexp_child(n, 4));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "hxtype") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        e = hexpr_new(r->s, HX_TYPE, rd_pos(n));
        e->tyarg = rd_ty(r, d + 1, sexp_child(n, 1));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "call") == 0) {
        const SexpNode *args;

        if (!rd_nargs(r, n, 3))
            return NULL;
        args = sexp_child(n, 2);
        if (!rd_is_list(args, "args")) {
            r->bad = true;
            return NULL;
        }
        e = hexpr_new(r->s, HX_CALL, rd_pos(n));
        e->a = rd_expr(r, d + 1, sexp_child(n, 1));
        cnt = (uint32_t)(sexp_child_count(args) - 1);
        if (cnt)
            e->list.v = arena_alloc(r->s->arena, cnt * sizeof *e->list.v);
        for (i = 0; i < cnt; i++) {
            HirExpr *arg = rd_expr(r, d + 1, sexp_child(args, i + 1));

            if (r->bad)
                return NULL;
            e->list.v[e->list.n++] = arg;
        }
        e->def = rd_dref(r, d + 1, sexp_child(n, 3));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "unary") == 0 || strcmp(tag, "borrow") == 0) {
        if (!rd_nargs(r, n, 2))
            return NULL;
        e = hexpr_new(r->s, tag[0] == 'u' ? HX_UNARY : HX_BORROW, rd_pos(n));
        e->op = (uint32_t)rd_u64(r, sexp_child(n, 1));
        e->a = rd_expr(r, d + 1, sexp_child(n, 2));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "binary") == 0) {
        if (!rd_nargs(r, n, 3))
            return NULL;
        e = hexpr_new(r->s, HX_BINARY, rd_pos(n));
        e->op = (uint32_t)rd_u64(r, sexp_child(n, 1));
        e->a = rd_expr(r, d + 1, sexp_child(n, 2));
        e->b = rd_expr(r, d + 1, sexp_child(n, 3));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "cast") == 0) {
        if (!rd_nargs(r, n, 2))
            return NULL;
        e = hexpr_new(r->s, HX_CAST, rd_pos(n));
        e->tyarg = rd_ty(r, d + 1, sexp_child(n, 1));
        e->a = rd_expr(r, d + 1, sexp_child(n, 2));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "index") == 0 || strcmp(tag, "or") == 0) {
        if (!rd_nargs(r, n, 2))
            return NULL;
        e = hexpr_new(r->s, tag[0] == 'i' ? HX_INDEX : HX_OR, rd_pos(n));
        e->a = rd_expr(r, d + 1, sexp_child(n, 1));
        e->b = rd_expr(r, d + 1, sexp_child(n, 2));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "sliceop") == 0) {
        if (!rd_nargs(r, n, 3))
            return NULL;
        e = hexpr_new(r->s, HX_SLICEOP, rd_pos(n));
        e->a = rd_expr(r, d + 1, sexp_child(n, 1));
        e->b = rd_expr(r, d + 1, sexp_child(n, 2));
        e->c = rd_expr(r, d + 1, sexp_child(n, 3));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "deref") == 0 || strcmp(tag, "try") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        e = hexpr_new(r->s, tag[0] == 'd' ? HX_DEREF : HX_TRY, rd_pos(n));
        e->a = rd_expr(r, d + 1, sexp_child(n, 1));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "orelse") == 0) {
        HirScope *bs, *save;
        HirPat *pat;

        if (!rd_nargs(r, n, 4))
            return NULL;
        e = hexpr_new(r->s, HX_ORELSE, rd_pos(n));
        e->a = rd_expr(r, d + 1, sexp_child(n, 1));
        e->b = rd_expr(r, d + 1, sexp_child(n, 2));
        bs = scope_new(r->s, r->sc, 3);
        save = r->sc;
        r->sc = bs;
        pat = rd_pat(r, d + 1, sexp_child(n, 4));
        e->c = rd_expr(r, d + 1, sexp_child(n, 3));
        r->sc = save;
        e->ext = (void *)pat;
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "if") == 0) {
        if (!rd_nargs(r, n, 3))
            return NULL;
        e = hexpr_new(r->s, HX_IF, rd_pos(n));
        e->a = rd_expr(r, d + 1, sexp_child(n, 1));
        e->b = rd_expr(r, d + 1, sexp_child(n, 2));
        e->c = rd_expr(r, d + 1, sexp_child(n, 3));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "match") == 0) {
        const SexpNode *arms;

        if (!rd_nargs(r, n, 2))
            return NULL;
        arms = sexp_child(n, 2);
        if (!rd_is_list(arms, "arms")) {
            r->bad = true;
            return NULL;
        }
        e = hexpr_new(r->s, HX_MATCH, rd_pos(n));
        e->a = rd_expr(r, d + 1, sexp_child(n, 1));
        cnt = (uint32_t)(sexp_child_count(arms) - 1);
        if (cnt) {
            e->arms = arena_alloc(r->s->arena, cnt * sizeof *e->arms);
            memset(e->arms, 0, cnt * sizeof *e->arms);
        }
        for (i = 0; i < cnt; i++) {
            const SexpNode *an = sexp_child(arms, i + 1);
            HirScope *as, *save;
            HirArm *ar;

            if (!rd_is_list(an, "arm") || !rd_nargs(r, an, 3)) {
                r->bad = true;
                return NULL;
            }
            as = scope_new(r->s, r->sc, 4);
            save = r->sc;
            r->sc = as;
            ar = &e->arms[e->narms];
            ar->pos = rd_pos(an);
            ar->scope = as;
            ar->pat = rd_pat(r, d + 1, sexp_child(an, 1));
            ar->guard = rd_expr(r, d + 1, sexp_child(an, 2));
            ar->body = rd_expr(r, d + 1, sexp_child(an, 3));
            r->sc = save;
            if (r->bad)
                return NULL;
            e->narms++;
        }
        return e;
    }
    if (strcmp(tag, "block") == 0) {
        if (!rd_nargs(r, n, 2))
            return NULL;
        e = hexpr_new(r->s, HX_BLOCK, rd_pos(n));
        e->flags2 = (uint32_t)rd_u64(r, sexp_child(n, 1));
        e->block = rd_block(r, d + 1, sexp_child(n, 2));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "sizeof") == 0 || strcmp(tag, "alignof") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        e = hexpr_new(r->s, tag[0] == 's' ? HX_SIZEOF : HX_ALIGNOF, rd_pos(n));
        e->tyarg = rd_ty(r, d + 1, sexp_child(n, 1));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "array") == 0 || strcmp(tag, "tuple") == 0) {
        e = hexpr_new(r->s, tag[0] == 'a' ? HX_ARRAY : HX_TUPLE, rd_pos(n));
        cnt = (uint32_t)(sexp_child_count(n) - 1);
        if (cnt)
            e->list.v = arena_alloc(r->s->arena, cnt * sizeof *e->list.v);
        for (i = 0; i < cnt; i++) {
            HirExpr *x = rd_expr(r, d + 1, sexp_child(n, i + 1));

            if (r->bad)
                return NULL;
            e->list.v[e->list.n++] = x;
        }
        return e;
    }
    if (strcmp(tag, "structlit") == 0) {
        e = hexpr_new(r->s, HX_STRUCTLIT, rd_pos(n));
        e->a = rd_expr(r, d + 1, sexp_child(n, 1));
        cnt = (uint32_t)(sexp_child_count(n) - 2);
        if (cnt) {
            e->list.v = arena_alloc(r->s->arena, cnt * sizeof *e->list.v);
            e->fnames = arena_alloc(r->s->arena, cnt * sizeof *e->fnames);
        }
        for (i = 0; i < cnt; i++) {
            const SexpNode *f = sexp_child(n, i + 2);
            Sym fn;
            HirExpr *x;

            if (!rd_is_list(f, "field") || !rd_nargs(r, f, 2)) {
                r->bad = true;
                return NULL;
            }
            fn = rd_sym(r, sexp_child(f, 1));
            x = rd_expr(r, d + 1, sexp_child(f, 2));
            if (r->bad)
                return NULL;
            e->fnames[e->list.n] = fn;
            e->list.v[e->list.n++] = x;
        }
        return e;
    }
    if (strcmp(tag, "closure") == 0) {
        const SexpNode *ps, *rt, *bd, *cs;
        HirScope *csc, *save;

        if (!rd_nargs(r, n, 6))
            return NULL;
        ps = sexp_child(n, 2);
        rt = sexp_child(n, 3);
        bd = sexp_child(n, 4);
        cs = sexp_child(n, 5);
        if (!rd_is_list(ps, "params") || !rd_is_list(rt, "ret") ||
            !rd_nargs(r, rt, 1) || !rd_is_list(bd, "body") ||
            !rd_nargs(r, bd, 1) || !rd_is_list(cs, "caps")) {
            r->bad = true;
            return NULL;
        }
        e = hexpr_new(r->s, HX_CLOSURE, rd_pos(n));
        e->flags2 = (uint32_t)rd_u64(r, sexp_child(n, 1));
        save = r->sc;
        csc = scope_new(r->s, save, 2);
        r->sc = csc;
        cnt = (uint32_t)(sexp_child_count(ps) - 1);
        if (cnt)
            e->params.v = arena_alloc(r->s->arena, cnt * sizeof *e->params.v);
        for (i = 0; i < cnt; i++) {
            const SexpNode *p = sexp_child(ps, i + 1);
            Sym pn;
            uint32_t fl;
            HirDef *pd;

            if (!rd_is_list(p, "p") || !rd_nargs(r, p, 3)) {
                r->bad = true;
                r->sc = save;
                return NULL;
            }
            pn = rd_sym(r, sexp_child(p, 1));
            fl = (uint32_t)rd_u64(r, sexp_child(p, 2));
            pd = hdef_new(r->s, DK_PARAM, pn, rd_pos(p), r->unit);
            pd->flags |= fl & (DF_MUTABLE | DF_REST);
            pd->as.local.ty = rd_ty(r, d + 1, sexp_child(p, 3));
            if (r->sc)
                (void)scope_declare(r->sc, pd);
            e->params.v[e->params.n++] = pd;
        }
        e->ret = rd_ty(r, d + 1, sexp_child(rt, 1));
        e->block = rd_block(r, d + 1, sexp_child(bd, 1));
        r->sc = save;
        if (r->bad)
            return NULL;
        cnt = (uint32_t)(sexp_child_count(cs) - 1);
        if (cnt)
            e->caps = arena_alloc(r->s->arena, cnt * sizeof *e->caps);
        for (i = 0; i < cnt; i++) {
            const SexpNode *c = sexp_child(cs, i + 1);
            HirDef *var;
            uint64_t mode;

            if (!rd_is_list(c, "cap") || !rd_nargs(r, c, 2)) {
                r->bad = true;
                return NULL;
            }
            var = rd_dref(r, d + 1, sexp_child(c, 1));
            mode = rd_u64(r, sexp_child(c, 2));
            if (r->bad)
                return NULL;
            e->caps[e->ncaps].var = var;
            e->caps[e->ncaps].mode = (int)mode;
            e->caps[e->ncaps].pos = rd_pos(c);
            e->ncaps++;
        }
        e->caps_written = rd_bool(r, sexp_child(n, 6));
        return r->bad ? NULL : e;
    }
    if (strcmp(tag, "other") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        e = hexpr_new(r->s, HX_OTHER, rd_pos(n));
        e->other = (uint32_t)rd_u64(r, sexp_child(n, 1));
        return r->bad ? NULL : e;
    }
    r->bad = true;
    return NULL;
}

static HirStmt *rd_stmt(Rd *r, int d, const SexpNode *n) {
    HirStmt *st;
    const char *tag;

    if (r->bad || rd_is_null(n))
        return NULL;
    if (d > 256 || n->kind != SEXP_LIST || !n->kids || n->kids->kind != SEXP_ATOM) {
        r->bad = true;
        return NULL;
    }
    tag = n->kids->text;
    st = arena_alloc(r->s->arena, sizeof *st);
    memset(st, 0, sizeof *st);
    st->pos = rd_pos(n);
    if (strcmp(tag, "let") == 0) {
        if (!rd_nargs(r, n, 3))
            return NULL;
        st->kind = HS_LET;
        st->pat = rd_pat(r, d + 1, sexp_child(n, 1));
        st->ty = rd_ty(r, d + 1, sexp_child(n, 2));
        st->init = rd_expr(r, d + 1, sexp_child(n, 3));
        return r->bad ? NULL : st;
    }
    if (strcmp(tag, "assign") == 0) {
        if (!rd_nargs(r, n, 3))
            return NULL;
        st->kind = HS_ASSIGN;
        st->op = (uint32_t)rd_u64(r, sexp_child(n, 1));
        st->e = rd_expr(r, d + 1, sexp_child(n, 2));
        st->init = rd_expr(r, d + 1, sexp_child(n, 3));
        return r->bad ? NULL : st;
    }
    if (strcmp(tag, "expr") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        st->kind = HS_EXPR;
        st->e = rd_expr(r, d + 1, sexp_child(n, 1));
        return r->bad ? NULL : st;
    }
    if (strcmp(tag, "return") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        st->kind = HS_RETURN;
        st->e = rd_expr(r, d + 1, sexp_child(n, 1));
        return r->bad ? NULL : st;
    }
    if (strcmp(tag, "if") == 0) {
        if (!rd_nargs(r, n, 3))
            return NULL;
        st->kind = HS_IF;
        st->e = rd_expr(r, d + 1, sexp_child(n, 1));
        st->then = rd_block(r, d + 1, sexp_child(n, 2));
        st->els = rd_block(r, d + 1, sexp_child(n, 3));
        return r->bad ? NULL : st;
    }
    if (strcmp(tag, "while") == 0) {
        if (!rd_nargs(r, n, 2))
            return NULL;
        st->kind = HS_WHILE;
        st->e = rd_expr(r, d + 1, sexp_child(n, 1));
        st->then = rd_block(r, d + 1, sexp_child(n, 2));
        return r->bad ? NULL : st;
    }
    if (strcmp(tag, "for") == 0) {
        const SexpNode *b = sexp_child(n, 1);
        HirScope *outer, *save;

        if (!rd_nargs(r, n, 3))
            return NULL;
        st->kind = HS_FOR;
        outer = scope_new(r->s, r->sc, 3);
        save = r->sc;
        r->sc = outer;
        if (!rd_is_null(b)) {
            Sym bn;

            if (!rd_is_list(b, "local") || !rd_nargs(r, b, 1)) {
                r->bad = true;
                r->sc = save;
                return NULL;
            }
            bn = rd_sym(r, sexp_child(b, 1));
            if (r->bad) {
                r->sc = save;
                return NULL;
            }
            if (bn) {
                HirDef *bd = hdef_new(r->s, DK_LOCAL, bn, rd_pos(n), r->unit);

                bd->flags |= DF_MUTABLE;
                st->def = bd;
                if (r->sc)
                    (void)scope_declare(r->sc, bd);
            }
        }
        st->e = rd_expr(r, d + 1, sexp_child(n, 2));
        st->then = rd_block(r, d + 1, sexp_child(n, 3));
        r->sc = save;
        return r->bad ? NULL : st;
    }
    if (strcmp(tag, "match") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        st->kind = HS_MATCH;
        st->e = rd_expr(r, d + 1, sexp_child(n, 1));
        return r->bad ? NULL : st;
    }
    if (strcmp(tag, "break") == 0 || strcmp(tag, "continue") == 0 ||
        strcmp(tag, "goto") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        st->kind = tag[0] == 'b' ? HS_BREAK
                   : (tag[0] == 'c' ? HS_CONTINUE : HS_GOTO);
        st->def = rd_dref(r, d + 1, sexp_child(n, 1));
        return r->bad ? NULL : st;
    }
    if (strcmp(tag, "defer") == 0 || strcmp(tag, "unsafe") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        st->kind = tag[0] == 'd' ? HS_DEFER : HS_UNSAFE;
        st->then = rd_block(r, d + 1, sexp_child(n, 1));
        return r->bad ? NULL : st;
    }
    if (strcmp(tag, "label") == 0) {
        if (!rd_nargs(r, n, 2))
            return NULL;
        st->kind = HS_LABEL;
        st->def = rd_dref(r, d + 1, sexp_child(n, 1));
        st->then = rd_block(r, d + 1, sexp_child(n, 2));
        return r->bad ? NULL : st;
    }
    if (strcmp(tag, "block") == 0) {
        if (!rd_nargs(r, n, 2))
            return NULL;
        st->kind = HS_BLOCK;
        st->flags2 = (uint32_t)rd_u64(r, sexp_child(n, 1));
        st->then = rd_block(r, d + 1, sexp_child(n, 2));
        return r->bad ? NULL : st;
    }
    if (strcmp(tag, "when-ct") == 0) {
        if (!rd_nargs(r, n, 0))
            return NULL;
        st->kind = HS_WHEN_CT;
        return st;
    }
    if (strcmp(tag, "other") == 0) {
        if (!rd_nargs(r, n, 1))
            return NULL;
        st->kind = HS_OTHER;
        st->flags2 = (uint32_t)rd_u64(r, sexp_child(n, 1));
        return r->bad ? NULL : st;
    }
    r->bad = true;
    return NULL;
}

static HirBlock *rd_block(Rd *r, int d, const SexpNode *n) {
    HirBlock *b;
    HirScope *inner, *save;
    const SexpNode *ss, *tl, *k;
    uint32_t cnt;

    if (r->bad || rd_is_null(n))
        return NULL;
    if (d > 256 || n->kind != SEXP_LIST || sexp_child_count(n) != 3 ||
        !rd_is_list(sexp_child(n, 1), "stmts") ||
        !rd_is_list(sexp_child(n, 2), "tail") ||
        sexp_child_count(sexp_child(n, 2)) != 2) {
        r->bad = true;
        return NULL;
    }
    b = arena_alloc(r->s->arena, sizeof *b);
    memset(b, 0, sizeof *b);
    b->pos = rd_pos(n);
    inner = scope_new(r->s, r->sc, 3);
    b->scope = inner;
    save = r->sc;
    r->sc = inner;
    ss = sexp_child(n, 1);
    tl = sexp_child(n, 2);
    cnt = (uint32_t)(sexp_child_count(ss) - 1);
    if (cnt)
        b->stmts.v = arena_alloc(r->s->arena, cnt * sizeof *b->stmts.v);
    for (k = ss->kids ? ss->kids->next : NULL; k; k = k->next) {
        HirStmt *st = rd_stmt(r, d + 1, k);

        if (r->bad)
            break;
        if (st)
            b->stmts.v[b->stmts.n++] = st;
    }
    b->tail = rd_expr(r, d + 1, sexp_child(tl, 1));
    r->sc = save;
    if (r->bad)
        return NULL;
    return b;
}

/* Materialise the queued BODY of `d` (an exported stub of `m`). The body is
   fresh, unchecked HIR: the importer's typer checks it in its own context.
   `cx.params` holds the generic parameters already read from `@decls`, and
   `fs` adds the function's own parameters to the lexical scope. */
static HirBlock *inline_body_build(Sema *s, HirDef *d, const SexpNode *body) {
    Rd r;
    HirScope *params, *fs;
    HirBlock *b;
    uint32_t i;

    memset(&r, 0, sizeof r);
    r.s = s;
    r.names = true;
    r.unit = d->unit;
    r.cx.s = s;
    r.cx.a = s->arena;
    r.cx.mod = d->unit ? d->unit->mod : NULL;
    params = scope_new(s, NULL, 2);
    r.cx.params = params;
    for (i = 0; i < d->as.fn.gen.params.n; i++)
        if (d->as.fn.gen.params.v[i])
            (void)scope_declare(params, d->as.fn.gen.params.v[i]);
    fs = scope_new(s, params, 2);
    for (i = 0; i < d->as.fn.params.n; i++)
        if (d->as.fn.params.v[i])
            (void)scope_declare(fs, d->as.fn.params.v[i]);
    r.sc = fs;
    b = rd_block(&r, 0, body);
    if (r.bad)
        return NULL;
    return b;
}

/* Link one queued record onto `m`'s export stub. A record whose item is not
   an exported function/method of `m`, whose stub already has a body, or whose
   stored body does not build is skipped: a malformed stored body leaves that
   function without a body. */
static bool inline_record_attach(Sema *s, Module *m, InlinePending *p) {
    HirDef *d;

    if (!s || !m || !m->exp || !p || !p->name)
        return false;
    d = scope_member(m->exp->pub, p->name);
    if (!d || (d->kind != DK_FN && d->kind != DK_METHOD))
        return false;
    if (p->method != (d->kind == DK_METHOD))
        return false;
    if (d->as.fn.body)
        return false;
    {
        HirBlock *b = inline_body_build(s, d, p->body);

        if (!b)
            return false;
        d->as.fn.body = b;
    }
    return true;
}

static IfaceInlineQ *inline_q(Sema *s) {
    IfaceInlineQ *q = s->iface_inline;

    if (!q) {
        q = arena_alloc(s->arena, sizeof *q);
        memset(q, 0, sizeof *q);
        s->iface_inline = q;
    }
    return q;
}

static void inline_q_push(Sema *s, InlinePending p) {
    IfaceInlineQ *q = inline_q(s);

    if (q->n == q->cap) {
        uint32_t cap = q->cap ? q->cap * 2 : 8;
        InlinePending *v = arena_alloc(s->arena, cap * sizeof *v);

        if (q->n)
            memcpy(v, q->v, q->n * sizeof *v);
        q->v = v;
        q->cap = cap;
    }
    q->v[q->n++] = p;
}

/* The `IfaceReadFn`: validate every record and queue it (or attach it at once
   when the caller already has the module's stubs). A malformed record is
   reported the way `sci_read`'s other readers report a bad interface: the
   callback returns non-zero and `sci_read` returns NULL. */
int iface_inline_read(Sema *s, Module *m, const SexpNode *section) {
    const SexpNode *rec;

    if (!s || !section || !rd_is_list(section, "@inline"))
        return 1;
    for (rec = section->kids ? section->kids->next : NULL; rec; rec = rec->next) {
        const SexpNode *name_n, *body_n, *self_n;
        const char *rel;
        InlinePending p;
        Rd rv;
        size_t k;
        bool method;

        if (rec->kind != SEXP_LIST || !rec->kids || rec->kids->kind != SEXP_ATOM)
            return 1;
        method = sexp_is_atom(rec->kids, "method");
        if (!method && !sexp_is_atom(rec->kids, "fn"))
            return 1;
        rel = sexp_str_data(sexp_child(rec, 1), NULL);
        name_n = sexp_child(rec, 2);
        if (!rel || !name_n || name_n->kind != SEXP_ATOM)
            return 1;
        if (name_n->len == 1 && name_n->text[0] == '_')
            return 1;
        k = 3;
        if (method) {
            self_n = sexp_child(rec, 3);
            if (!rd_is_list(self_n, "self") || sexp_child_count(self_n) != 2 ||
                !sexp_child(self_n, 1) ||
                sexp_child(self_n, 1)->kind != SEXP_ATOM)
                return 1;
            k = 4;
        }
        body_n = sexp_child(rec, k);
        if (!rd_is_list(body_n, "body") || sexp_child_count(body_n) != 2 ||
            sexp_child(rec, k + 1))
            return 1;
        memset(&rv, 0, sizeof rv);
        rv.s = s;
        rv.names = false;
        rv.cx.s = s;
        rv.cx.a = s->arena;
        if (!rd_block(&rv, 0, sexp_child(body_n, 1)) || rv.bad)
            return 1;
        memset(&p, 0, sizeof p);
        p.rel = arena_strndup(s->arena, rel, strlen(rel));
        p.name = intern(s->in, name_n->text, name_n->len);
        p.method = method;
        p.body = sexp_child(body_n, 1);
        if (m && m->exp) {
            p.done = true;
            (void)inline_record_attach(s, m, &p);
            p.body = NULL;
        } else {
            inline_q_push(s, p);
        }
    }
    return 0;
}

uint32_t iface_inline_attach(Sema *s, Module *m) {
    IfaceInlineQ *q;
    const char *rel;
    uint32_t i, n = 0;

    if (!s || !m || !m->exp)
        return 0;
    q = s->iface_inline;
    if (!q)
        return 0;
    rel = sci_module_rel(m);
    for (i = 0; i < q->n; i++) {
        InlinePending *p = &q->v[i];

        if (p->done || !p->rel || strcmp(p->rel, rel) != 0)
            continue;
        p->done = true;
        if (inline_record_attach(s, m, p))
            n++;
        p->body = NULL;
    }
    return n;
}

/* Collect public imported functions marked pragma(inline) that carry an
   attached body. The caller owns the returned arena array of pointers; the
   importer rechecks and lowers these bodies into its own translation unit. */
const HirDef **iface_inline_imported(Sema *s, const HirUnit *u, uint32_t *out_n) {
    const HirDef **v = NULL;
    uint32_t n = 0, cap = 0, nm = 0;
    Module *const *mods = s ? s->mods : NULL;

    (void)u;
    if (out_n)
        *out_n = 0;
    if (!s)
        return NULL;
    for (uint32_t mi = 0; mi < s->nmods; mi++) {
        Module *m = mods ? mods[mi] : NULL;
        HirScope *pub;

        if (!m || m->is_c || !m->exp || !m->exp->pub)
            continue;
        if (u && (m->unit == u || (m->unit && u->mod && m->unit->mod == u->mod)))
            continue;
        if (mi < s->nmods)
            nm++;
        pub = m->exp->pub;
        for (uint32_t k = 0; k < pub->n; k++) {
            HirDef *d = pub->v[k];
            bool seen = false;

            if (!d || (d->kind != DK_FN && d->kind != DK_METHOD))
                continue;
            if (!(d->attrs.flags & PA_INLINE) || !d->as.fn.body)
                continue;
            for (uint32_t j = 0; j < n; j++)
                if (v[j] == d) { seen = true; break; }
            if (seen)
                continue;
            if (n == cap) {
                uint32_t nc = cap ? cap * 2 : 8;
                const HirDef **nv = arena_alloc(s->arena, nc * sizeof *nv);
                if (n)
                    memcpy(nv, v, n * sizeof *nv);
                v = nv;
                cap = nc;
            }
            v[n++] = d;
        }
    }
    (void)nm;
    if (out_n)
        *out_n = n;
    return v;
}

HirBlock *iface_inline_body(Sema *s, Module *m, Sym name) {
    HirDef *d;

    if (!s || !m || !name)
        return NULL;
    (void)iface_inline_attach(s, m);
    d = m->exp ? scope_member(m->exp->pub, name) : NULL;
    if (!d || (d->kind != DK_FN && d->kind != DK_METHOD))
        return NULL;
    return d->as.fn.body;
}

/* ---- registration ---- */

int iface_inline_register(void) {
    static bool done;
    const IfaceKind *k;

    if (done)
        return 0;
    if (iface_register_kind("@" SCI_SECTION_INLINE, iface_inline_write,
                            iface_inline_read) == 0) {
        done = true;
        return 0;
    }
    /* Already registered by an earlier call in this translation unit (the
       plugin install ran, a test registered it too): idempotent success. A
       different owner of the name is a rejection. */
    k = iface_kind_find("@" SCI_SECTION_INLINE);
    if (k && k->write == iface_inline_write && k->read == iface_inline_read) {
        done = true;
        return 0;
    }
    return -1;
}
