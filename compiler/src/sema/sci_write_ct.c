/* Compile-time records of the `.crafti` interface.
 *
 * Everything in this file feeds `@decls`: the `ctfn` records that carry a
 * `comptime fn` body as padded source text, the ct closure (the `const` and `comptime fn`
 * items that a `pub comptime fn` can reach), constant values, and the hidden exports
 * of private items named freely by the quotes of a `pub comptime fn`.
 *
 * The module has no header of its own: `sci_write_ct_records` is the single
 * entry point a section writer calls, and the smaller record builders are
 * exported for tests and for a future reader. Layout is deterministic:
 * closure records follow declaration order, then hidden exports follow
 * declaration order.
 */

#include "sci_int.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ct/ct.h"
#include "ct/rest.h"
#include "ct/value.h"
#include "hash.h"
#include "interface.h"
#include "scope.h"
#include "syntax/ast.h"
#include "syntax/parser.h"
#include "syntax/tok.h"

/* ---- small s-expression helpers (local to this file) ---- */

static SexpNode *ct_atom(SciCtx *cx, const char *s) {
    return sexp_make_atom(cx->a, s);
}

static SexpNode *ct_uint(SciCtx *cx, uint64_t v) {
    char buf[24];

    snprintf(buf, sizeof buf, "%llu", (unsigned long long)v);
    return ct_atom(cx, buf);
}

static SexpNode *ct_tag(SciCtx *cx, const char *tag, SexpNode *const *kids, size_t n) {
    SexpNode **v = arena_alloc(cx->a, (n + 1) * sizeof *v);

    v[0] = ct_atom(cx, tag);
    if (n)
        memcpy(v + 1, kids, n * sizeof *v);
    return sexp_make_list(cx->a, v, n + 1);
}

static SexpNode *ct_tag0(SciCtx *cx, const char *tag) {
    return ct_tag(cx, tag, NULL, 0);
}

static SexpNode *ct_sym(SciCtx *cx, Sym s) {
    const char *p = s ? intern_str(cx->s->in, s, NULL) : NULL;

    return ct_atom(cx, p ? p : "?");
}

static SexpNode *ct_list_of(SciCtx *cx, const char *tag, SexpNode **kids, size_t n) {
    return ct_tag(cx, tag, kids, n);
}

/* ---- definition spelling ---- */

static const char *def_kind_name(DefKind k) {
    switch (k) {
    case DK_NONE: return "none";
    case DK_PRIM: return "prim";
    case DK_CTOR: return "ctor";
    case DK_STRUCT: return "struct";
    case DK_ENUM: return "enum";
    case DK_UNION: return "union";
    case DK_ALIAS: return "alias";
    case DK_VARIANT: return "variant";
    case DK_FIELD: return "field";
    case DK_FN: return "fn";
    case DK_CTFN: return "ctfn";
    case DK_METHOD: return "method";
    case DK_FOREIGN_FN: return "foreign-fn";
    case DK_FOREIGN_TYPE: return "foreign-type";
    case DK_CONST: return "const";
    case DK_VAR: return "var";
    case DK_REQ: return "protocol";
    case DK_REQ_OP: return "protocol-op";
    case DK_SATISFY: return "implement";
    case DK_LAW: return "law";
    case DK_TEST: return "test";
    case DK_MODULE: return "module";
    case DK_LOCAL: return "local";
    case DK_PARAM: return "param";
    case DK_TPARAM: return "type-param";
    case DK_CPARAM: return "const-param";
    case DK_LPARAM: return "lifetime-param";
    case DK_LABEL: return "label";
    }
    return "?";
}

static bool item_def(const HirDef *d) {
    if (!d)
        return false;
    switch (d->kind) {
    case DK_NONE: case DK_LOCAL: case DK_PARAM: case DK_TPARAM: case DK_CPARAM:
    case DK_LPARAM: case DK_LABEL: case DK_FIELD: case DK_VARIANT:
        return false;
    default:
        return true;
    }
}

static bool binder_def(const HirDef *d) {
    return d && !item_def(d) && d->kind != DK_NONE;
}

static const char *def_name_text(Sema *s, const HirDef *d) {
    const char *p;

    if (!d)
        return "?";
    p = d->name ? intern_str(s->in, d->name, NULL) : NULL;
    return p ? p : "?";
}

/* ---- ctfn bodies: source text with the original position restored ---- */

static SexpNode *padded_body(SciCtx *cx, const HirDef *d) {
    Sema *s = cx->s;
    const Node *ast = d ? d->ast : NULL;
    FileId f = ast ? ast->span.file : (d && d->unit ? d->unit->file : 0);
    const char *src;
    size_t srclen = 0;
    uint32_t lo = ast ? ast->span.lo : 0;
    uint32_t hi = ast ? ast->span.hi : 0;
    LineCol lc = { 1, 1 };
    Sb text = { 0 };
    SexpNode *origin[4];
    SexpNode *kids[2];
    const char *rel;
    size_t n;

    src = srcmap_text(s->map, f, &srclen);
    if (src)
        lc = srcmap_linecol(s->map, (Pos){ f, lo });

    for (uint32_t i = 1; i < lc.line; i++)
        sb_putc(&text, '\n');
    for (uint32_t i = 1; i < lc.col; i++)
        sb_putc(&text, ' ');
    if (src && hi > lo && hi <= srclen)
        sb_putn(&text, src + lo, hi - lo);

    rel = sci_module_rel(d && d->unit ? d->unit->mod : NULL);
    if (!*rel)
        rel = srcmap_path(s->map, f);
    origin[0] = ct_atom(cx, "origin");
    origin[1] = sexp_make_string(cx->a, rel ? rel : "", strlen(rel ? rel : ""));
    origin[2] = ct_uint(cx, lc.line);
    origin[3] = ct_uint(cx, lc.col);
    kids[0] = sexp_make_list(cx->a, origin, 4);
    n = sb_len(&text);
    kids[1] = sexp_make_string(cx->a, text.p ? text.p : "", n);
    sb_free(&text);
    return ct_list_of(cx, "body", kids, 2);
}

/* A `comptime fn` parameter keeps its kind: a `T: type` parameter is `(tparam T)`,
 * a syntax parameter that is not spelled by a type (`...expr`, `...token`,
 * `x: expr`) carries its category, and a plain typed parameter is its type.
 * Writing the type for a type parameter would lose the name and produce the
 * old `(params _)`, under which an imported call looked nullary. */
static SexpNode *params_sexp(SciCtx *cx, const HirDef *d) {
    uint32_t n = d ? d->as.fn.params.n : 0;
    SexpNode **v = n ? arena_alloc(cx->a, n * sizeof *v) : NULL;

    for (uint32_t i = 0; i < n; i++) {
        const HirDef *p = d->as.fn.params.v[i];
        int cat = p ? ct_param_cat(cx->s, p) : CT_REST_NONE;
        const char *cn = ct_cat_name(cat);

        if (p && p->kind == DK_TPARAM) {
            SexpNode *k[2];

            k[0] = ct_atom(cx, "tparam");
            k[1] = ct_sym(cx, p->name);
            v[i] = sexp_make_list(cx->a, k, 2);
        } else if (p && p->kind == DK_LPARAM) {
            SexpNode *k[2];

            k[0] = ct_atom(cx, "lparam");
            k[1] = ct_sym(cx, p->name);
            v[i] = sexp_make_list(cx->a, k, 2);
        } else if (p && p->kind == DK_CPARAM) {
            SexpNode *k[2];

            k[0] = ct_atom(cx, "cparam");
            k[1] = p->as.local.ty ? sci_ty_to_sexp(cx, p->as.local.ty)
                                  : ct_sym(cx, p->name);
            v[i] = sexp_make_list(cx->a, k, 2);
        } else if (p && (p->flags & DF_REST)) {
            SexpNode *k[2];

            k[0] = ct_atom(cx, "rest");
            k[1] = ct_atom(cx, cn ? cn : "token");
            v[i] = sexp_make_list(cx->a, k, 2);
        } else if (cn && cat != CT_REST_TOKEN) {
            SexpNode *k[2];

            k[0] = ct_atom(cx, "cat");
            k[1] = ct_atom(cx, cn);
            v[i] = sexp_make_list(cx->a, k, 2);
        } else {
            v[i] = sci_ty_to_sexp(cx, p ? p->as.local.ty : NULL);
        }
    }
    return ct_list_of(cx, "params", v, n);
}

static SexpNode *ret_sexp(SciCtx *cx, const HirDef *d) {
    return sci_ty_to_sexp(cx, d ? d->as.fn.ret : NULL);
}

/* (ctfn [pub] NAME (params T...) (ret T) (body...)) */
SexpNode *sci_ctfn_record(SciCtx *cx, const HirDef *d) {
    SexpNode *kids[5];
    size_t n = 0;

    kids[n++] = sexp_make_atom(cx->a, "ctfn");
    if (d && (d->flags & DF_PUB))
        kids[n++] = ct_atom(cx, "pub");
    kids[n++] = ct_sym(cx, d ? d->name : 0);
    kids[n++] = params_sexp(cx, d);
    kids[n++] = ret_sexp(cx, d);
    {
        SexpNode *all[6];
        size_t k = n;                     /* keep the head and the signature */

        memcpy(all, kids, n * sizeof *all);
        all[k++] = padded_body(cx, d);
        return sexp_make_list(cx->a, all, k);
    }
}

/* ---- constant values ---- */

static SexpNode *val_sexp(SciCtx *cx, const CtVal *v);

static SexpNode *agg_type_sexp(SciCtx *cx, const HirDef *d) {
    HirTy t;

    memset(&t, 0, sizeof t);
    t.kind = HT_NAME;
    t.def = (HirDef *)d;
    return sci_ty_to_sexp(cx, &t);
}

/* The width and signedness a value carries, in the interface's spelling. A
 * `CtVal` records only `bits` and `sgn`, so the truthful name is `iN`/`uN`: a
 * 64-bit value used to be written `isize`/`usize`, which claims something the
 * value does not know (it may come from an `i64`, and `isize` is 32 bits on a
 * 32-bit target), so a reader could change the width or the signedness of a
 * value above 2^31. `untyped` keeps meaning "no width yet". */
static void int_type_name(char *buf, size_t n, int bits, bool sgn) {
    if (bits == 0)
        snprintf(buf, n, "untyped");
    else
        snprintf(buf, n, "%c%d", sgn ? 'i' : 'u', bits);
}

static SexpNode *val_sexp(SciCtx *cx, const CtVal *v) {
    char tbuf[16];

    if (!v)
        return ct_atom(cx, "_");
    switch (v->k) {
    case CV_VOID:
        return ct_tag0(cx, "void");
    case CV_INT: {
        SexpNode *k[2];
        char nbuf[32];

        int_type_name(tbuf, sizeof tbuf, v->bits, v->sgn);
        k[0] = ct_atom(cx, tbuf);
        if (v->sgn)
            snprintf(nbuf, sizeof nbuf, "%lld", (long long)v->as.i);
        else
            snprintf(nbuf, sizeof nbuf, "%llu", (unsigned long long)v->as.u);
        k[1] = ct_atom(cx, nbuf);
        return ct_tag(cx, "int", k, 2);
    }
    case CV_FLOAT: {
        SexpNode *k[2];
        char nbuf[64];

        k[0] = ct_atom(cx, v->bits == 32 ? "f32" : "f64");
        snprintf(nbuf, sizeof nbuf, "%.17g", v->as.f);
        k[1] = ct_atom(cx, nbuf);
        return ct_tag(cx, "float", k, 2);
    }
    case CV_BOOL:
        return ct_atom(cx, v->as.b ? "true" : "false");
    case CV_CHAR: {
        SexpNode *k[1];

        k[0] = ct_uint(cx, v->as.ch);
        return ct_tag(cx, "char", k, 1);
    }
    case CV_STR: {
        SexpNode *k[1];

        k[0] = sexp_make_string(cx->a, v->as.s.p ? v->as.s.p : "", v->as.s.n);
        return ct_tag(cx, "str", k, 1);
    }
    case CV_BYTES: {
        SexpNode *k[1];

        k[0] = sexp_make_string(cx->a, v->as.s.p ? v->as.s.p : "", v->as.s.n);
        return ct_tag(cx, "bytes", k, 1);
    }
    case CV_ARRAY:
    case CV_TUPLE:
    case CV_SLICE: {
        size_t n = v->as.arr.n;
        SexpNode **k = n ? arena_alloc(cx->a, n * sizeof *k) : NULL;
        const char *tag = v->k == CV_ARRAY ? "array" : v->k == CV_TUPLE ? "tuple" : "slice";

        for (size_t i = 0; i < n; i++)
            k[i] = val_sexp(cx, &v->as.arr.v[i]);
        return ct_list_of(cx, tag, k, n);
    }
    case CV_STRUCT: {
        size_t n = v->as.agg.n;
        SexpNode **k = arena_alloc(cx->a, (n + 1) * sizeof *k);

        k[0] = agg_type_sexp(cx, v->as.agg.def);
        for (size_t i = 0; i < n; i++)
            k[i + 1] = val_sexp(cx, &v->as.agg.v[i]);
        return ct_list_of(cx, "struct", k, n + 1);
    }
    case CV_ENUM: {
        const HirDef *var = NULL;
        size_t n = v->as.agg.n;
        SexpNode **all = arena_alloc(cx->a, (n + 3) * sizeof *all);

        if (v->as.agg.def && v->as.agg.def->kind == DK_ENUM &&
            v->as.agg.variant < v->as.agg.def->as.en.variants.n)
            var = v->as.agg.def->as.en.variants.v[v->as.agg.variant];
        all[0] = ct_atom(cx, "enum");
        all[1] = agg_type_sexp(cx, v->as.agg.def);
        all[2] = var ? ct_sym(cx, var->name) : ct_uint(cx, v->as.agg.variant);
        for (size_t i = 0; i < n; i++)
            all[i + 3] = val_sexp(cx, &v->as.agg.v[i]);
        return sexp_make_list(cx->a, all, n + 3);
    }
    case CV_TYPE: {
        SexpNode *k[1];

        k[0] = sci_ty_to_sexp(cx, v->as.ty);
        return ct_tag(cx, "type", k, 1);
    }
    case CV_TOKEN:
        return ct_tag0(cx, "token");
    case CV_TOKBUF:
        return ct_tag0(cx, "tokens");
    case CV_PROP:
        return ct_tag0(cx, "prop");
    }
    return ct_tag0(cx, "opaque");
}

SexpNode *sci_const_value(SciCtx *cx, const CtVal *v) {
    return val_sexp(cx, v);
}

static const CtVal *const_value(SciCtx *cx, HirDef *d) {
    const CtVal *v = NULL;

    if (!d || d->kind != DK_CONST)
        return NULL;
    if (d->as.cnst.cval)
        return d->as.cnst.cval;
    if (cx->s->hooks.eval_const) {
        if (cx->s->hooks.eval_const(cx->s, d, &v) != 0)
            v = NULL;
    } else if (ct_eval_const(cx->s, d, &v) != 0) {
        v = NULL;
    }
    return v;
}

/* Embedded bytes are dependencies, not interface data: `meta.embed` records
   the embed entry and the interface staleness check re-reads the file. Do not
   copy the payload into `(val ...)`, or every .crafti would carry the bytes. */
static bool val_stores_embed(const CtVal *v) {
    switch (v->k) {
    case CV_BYTES:
        return true;
    case CV_ARRAY:
    case CV_TUPLE:
    case CV_SLICE:
        for (size_t i = 0; i < v->as.arr.n; i++)
            if (val_stores_embed(&v->as.arr.v[i]))
                return true;
        return false;
    case CV_STRUCT:
    case CV_ENUM:
        for (size_t i = 0; i < v->as.agg.n; i++)
            if (val_stores_embed(&v->as.agg.v[i]))
                return true;
        return false;
    default:
        return false;
    }
}

/* `(val V)` for a constant record, evaluating the definition when needed;
   NULL when the constant has no compile-time value. Public const records use
   this alongside `(init ...)` so importers can fold the value. */
SexpNode *sci_const_val_record(SciCtx *cx, HirDef *d) {
    const CtVal *v = const_value(cx, d);

    if (!v || val_stores_embed(v))
        return NULL;
    {
        SexpNode *k[1];

        k[0] = val_sexp(cx, v);
        return ct_tag(cx, "val", k, 1);
    }
}

/* (const [pub] NAME (ty T) (val V)) */
SexpNode *sci_const_record(SciCtx *cx, HirDef *d) {
    const CtVal *v = const_value(cx, d);
    SexpNode *kids[5];
    size_t n = 0;

    kids[n++] = ct_atom(cx, "const");
    if (d && (d->flags & DF_PUB))
        kids[n++] = ct_atom(cx, "pub");
    kids[n++] = ct_sym(cx, d ? d->name : 0);
    {
        SexpNode *k[1];

        k[0] = sci_ty_to_sexp(cx, d ? d->as.cnst.ty : NULL);
        kids[n++] = ct_tag(cx, "ty", k, 1);
    }
    if (v) {
        SexpNode *k[1];

        k[0] = val_sexp(cx, v);
        kids[n++] = ct_tag(cx, "val", k, 1);
    }
    return sexp_make_list(cx->a, kids, n);
}

/* ---- hidden exports ---- */

static SexpNode *fn_sig(SciCtx *cx, const HirDef *d) {
    SexpNode *kids[2];

    kids[0] = params_sexp(cx, d);
    kids[1] = ret_sexp(cx, d);
    return ct_tag(cx, "sig", kids, 2);
}

static SexpNode *def_sig(SciCtx *cx, const HirDef *d) {
    switch (d ? d->kind : DK_NONE) {
    case DK_FN: case DK_CTFN: case DK_METHOD: case DK_FOREIGN_FN: case DK_REQ_OP:
        return fn_sig(cx, d);
    case DK_CONST: case DK_VAR: {
        SexpNode *k[1];

        k[0] = sci_ty_to_sexp(cx, d->as.cnst.ty);
        return ct_tag(cx, "sig", k, 1);
    }
    case DK_ALIAS: {
        SexpNode *k[1];

        k[0] = sci_ty_to_sexp(cx, d->as.alias.target);
        return ct_tag(cx, "sig", k, 1);
    }
    default:
        return ct_tag0(cx, "sig");
    }
}

/* A name a identifier cannot spell: two underscores, then a stable
 * hash of the unit and the item, then the original spelling for debugging. */
static SexpNode *hidden_cname(SciCtx *cx, const HirDef *d) {
    const char *rel = sci_module_rel(d && d->unit ? d->unit->mod : NULL);
    const char *nm = def_name_text(cx->s, d);
    uint64_t h = hash_combine(hash_bytes(rel, strlen(rel)), hash_bytes(nm, strlen(nm)));
    Sb b = { 0 };
    SexpNode *out;

    sb_printf(&b, "__craft_ct_%016llx_%s", (unsigned long long)h, nm);
    out = sexp_make_string(cx->a, sb_str(&b), sb_len(&b));
    sb_free(&b);
    return out;
}

/* (hidden-export NAME KIND SIG (cname "...")) */
SexpNode *sci_hidden_export_record(SciCtx *cx, const HirDef *d) {
    SexpNode *k[4];

    k[0] = ct_sym(cx, d ? d->name : 0);
    k[1] = ct_atom(cx, def_kind_name(d ? d->kind : DK_NONE));
    k[2] = def_sig(cx, d);
    {
        SexpNode *c[1];

        c[0] = hidden_cname(cx, d);
        k[3] = ct_tag(cx, "cname", c, 1);
    }
    return ct_tag(cx, "hidden-export", k, 4);
}

/* ---- the ct closure and its hidden exports ---- */

typedef struct Scan {
    Sema *s;
    HirUnit *u;
    HirDefs seen;       /* reached const / comptime fn items */
    HirDefs hid;        /* private items the interface describes: names a
                           quote spells, plus private types a written
                           signature names */
    HirDefs done;       /* seen items whose body has been walked */
} Scan;

static bool defs_has(const HirDefs *ds, const HirDef *d) {
    for (uint32_t i = 0; ds && i < ds->n; i++)
        if (ds->v[i] == d)
            return true;
    return false;
}

static void defs_push(HirDefs *ds, HirDef *d) {
    if (!d || defs_has(ds, d))
        return;
    ds->v = realloc(ds->v, (ds->n + 1) * sizeof *ds->v);
    if (!ds->v)
        abort();
    ds->v[ds->n++] = d;
}

static void defs_free(HirDefs *ds) {
    free(ds->v);
    ds->v = NULL;
    ds->n = 0;
}

void sci_ct_defs_free(HirDefs *ds) {
    if (ds)
        defs_free(ds);
}

static void scan_add(Scan *sc, HirDef *d, bool hidden) {
    if (!d || d->unit != sc->u || !item_def(d))
        return;
    if (hidden && !(d->flags & DF_PUB))
        defs_push(&sc->hid, d);
    if (d->kind == DK_CTFN || d->kind == DK_CONST)
        defs_push(&sc->seen, d);
}

static bool skip_has(const HirDefs *skip, Sym name) {
    for (uint32_t i = 0; skip && i < skip->n; i++)
        if (skip->v[i] && skip->v[i]->name == name)
            return true;
    return false;
}

static void scan_quote(Scan *sc, const Node *q, const HirDefs *skip) {
    const Node *t;

    if (!q)
        return;
    t = q->kind == NK_QUOTE ? q->a : q;
    if (!t || t->kind != NK_TOKTREE)
        return;
    for (uint32_t i = 0; i < t->toks.n; i++) {
        const Token *tk = &t->toks.v[i];
        const Token *prev = i ? &t->toks.v[i - 1] : NULL;
        HirDef *d;

        if (tk->kind != TK_IDENT || !tk->sym)
            continue;
        /* `a.b` names a member, not a unit item. */
        if (prev && prev->kind == TK_PUNCT && prev->id == P_DOT)
            continue;
        if (skip_has(skip, tk->sym))
            continue;
        d = scope_member(sc->u->scope, tk->sym);
        if (d)
            scan_add(sc, d, true);
    }
}

static void walk_expr(Scan *sc, const HirExpr *e, const HirDefs *skip);

static void walk_block(Scan *sc, const HirBlock *b, const HirDefs *skip) {
    if (!b)
        return;
    for (uint32_t i = 0; i < b->stmts.n; i++) {
        const HirStmt *st = b->stmts.v[i];

        if (!st)
            continue;
        walk_expr(sc, st->e, skip);
        walk_expr(sc, st->init, skip);
        walk_block(sc, st->then, skip);
        walk_block(sc, st->els, skip);
        for (uint32_t k = 0; st->kids && k < st->kids->n; k++) {
            const HirStmt *kid = st->kids->v[k];

            if (kid)
                walk_expr(sc, kid->e, skip);
        }
    }
    walk_expr(sc, b->tail, skip);
}

static void walk_expr(Scan *sc, const HirExpr *e, const HirDefs *skip) {
    if (!e)
        return;
    switch (e->kind) {
    case HX_DEF:
    case HX_QUAL:
    case HX_LOCAL:
        scan_add(sc, e->def, false);
        if (e->via_alias)
            scan_add(sc, e->via_alias, false);
        break;
    case HX_QUOTE:
        scan_quote(sc, e->ast, skip);
        break;
    case HX_BLOCK:
        walk_block(sc, e->block, skip);
        break;
    case HX_MATCH:
        walk_expr(sc, e->a, skip);
        for (uint32_t i = 0; i < e->narms; i++) {
            walk_expr(sc, e->arms[i].guard, skip);
            walk_expr(sc, e->arms[i].body, skip);
        }
        break;
    case HX_CLOSURE:
        walk_block(sc, e->block, skip);
        break;
    case HX_CALL:
        scan_add(sc, e->def, false);
        walk_expr(sc, e->a, skip);
        for (uint32_t i = 0; i < e->list.n; i++)
            walk_expr(sc, e->list.v[i], skip);
        break;
    default:
        break;
    }
    walk_expr(sc, e->a, skip);
    walk_expr(sc, e->b, skip);
    walk_expr(sc, e->c, skip);
    for (uint32_t i = 0; i < e->list.n; i++)
        walk_expr(sc, e->list.v[i], skip);
}

static void collect_binders(Scan *sc, const HirExpr *e, HirDefs *skip) {
    if (!e)
        return;
    if (binder_def(e->def))
        defs_push(skip, e->def);
    for (uint32_t i = 0; i < e->params.n; i++)
        if (binder_def(e->params.v[i]))
            defs_push(skip, e->params.v[i]);
    collect_binders(sc, e->a, skip);
    collect_binders(sc, e->b, skip);
    collect_binders(sc, e->c, skip);
    for (uint32_t i = 0; i < e->list.n; i++)
        collect_binders(sc, e->list.v[i], skip);
    if (e->block) {
        for (uint32_t i = 0; i < e->block->stmts.n; i++) {
            const HirStmt *st = e->block->stmts.v[i];

            if (!st)
                continue;
            collect_binders(sc, st->e, skip);
            collect_binders(sc, st->init, skip);
            if (st->pat) {
                if (binder_def(st->pat->def))
                    defs_push(skip, st->pat->def);
            }
        }
        collect_binders(sc, e->block->tail, skip);
    }
}

static void scan_item(Scan *sc, HirDef *d) {
    HirDefs skip = { 0 };

    if (defs_has(&sc->done, d))
        return;
    defs_push(&sc->done, d);
    if (d->kind == DK_CTFN) {
        for (uint32_t i = 0; i < d->as.fn.params.n; i++) {
            HirDef *p = d->as.fn.params.v[i];

            if (binder_def(p))
                defs_push(&skip, p);
        }
        if (d->as.fn.body) {
            collect_binders(sc, d->as.fn.body->tail, &skip);
            walk_block(sc, d->as.fn.body, &skip);
        }
    } else if (d->kind == DK_CONST && d->as.cnst.init) {
        collect_binders(sc, d->as.cnst.init, &skip);
        walk_expr(sc, d->as.cnst.init, &skip);
    }
    defs_free(&skip);
}

/* ---- private types a written signature names ---- */

/* `(hidden NAME KIND)` deliberately carries no signature, so a private alias
 * that a *written* signature mentions would reach a consumer with no target:
 * the importer would hold an alias HirTy whose `as.alias.target` is NULL and
 * every use of it is E300 "alias 'X' has no target type". The quote scan
 * above only sees names spelled in a quote's token tree, so an alias named by
 * a return type (`pub fn make_int(v: i32) -> Int`) is invisible to it.
 *
 * A private alias therefore also gets a `(hidden-export NAME alias (sig T)
 * (cname...))` record, which the reader fills as the target (exports.c
 * fill_hidden_export). The walk is recursive because one alias may be
 * spelled through another: `type A = i32; type B = A;`.
 */
static void ty_private_aliases(Scan *sc, HirTy *t) {
    if (!t)
        return;
    if (t->kind == HT_NAME && t->def && t->def->kind == DK_ALIAS &&
        t->def->unit == sc->u && !(t->def->flags & DF_PUB)) {
        bool fresh = !defs_has(&sc->hid, t->def);

        defs_push(&sc->hid, t->def);
        if (fresh)
            ty_private_aliases(sc, t->def->as.alias.target);
    }
    for (uint32_t i = 0; i < t->args.n; i++)
        ty_private_aliases(sc, t->args.v[i]);
    if (!(t->args.n == 1 && t->args.v[0] == t->inner))
        ty_private_aliases(sc, t->inner);
    ty_private_aliases(sc, t->inner2);
}

/* Walk the signature of one item whose signature the interface writes. */
static void scan_sig(Scan *sc, HirDef *d) {
    if (!d)
        return;
    switch (d->kind) {
    case DK_FN: case DK_CTFN: case DK_METHOD: case DK_FOREIGN_FN: case DK_REQ_OP:
        for (uint32_t i = 0; i < d->as.fn.params.n; i++) {
            HirDef *p = d->as.fn.params.v[i];

            if (p)
                ty_private_aliases(sc, p->as.local.ty);
        }
        ty_private_aliases(sc, d->as.fn.ret);
        break;
    case DK_CONST: case DK_VAR:
        ty_private_aliases(sc, d->as.cnst.ty);
        break;
    case DK_ALIAS:
        ty_private_aliases(sc, d->as.alias.target);
        break;
    default:
        break;
    }
}

static void run_scan(Sema *s, const HirUnit *u, HirDefs *closure, HirDefs *hidden) {
    Scan sc;

    memset(&sc, 0, sizeof sc);
    sc.s = s;
    sc.u = (HirUnit *)u;
    /* Seed every pub comptime fn; private items are reached only through its body. */
    for (uint32_t i = 0; i < u->items.n; i++) {
        HirDef *d = u->items.v[i];

        if (d && d->kind == DK_CTFN && (d->flags & DF_PUB))
            defs_push(&sc.seen, d);
    }
    /* Walking an item can append to `seen`; the index continues over the
     * appended tail. */
    for (uint32_t i = 0; i < sc.seen.n; i++)
        scan_item(&sc, sc.seen.v[i]);

    /* Every signature the interface writes may name a private alias: the
     * public items below and the hidden exports collected above. `sc.hid`
     * grows as aliases are found, so the index continues over the tail. */
    for (uint32_t i = 0; i < sc.u->items.n; i++) {
        HirDef *d = sc.u->items.v[i];

        if (d && (d->flags & DF_PUB))
            scan_sig(&sc, d);
    }
    for (uint32_t i = 0; i < sc.hid.n; i++)
        scan_sig(&sc, sc.hid.v[i]);

    if (closure)
        *closure = sc.seen;
    else
        defs_free(&sc.seen);
    if (hidden)
        *hidden = sc.hid;
    else
        defs_free(&sc.hid);
    defs_free(&sc.done);
}

/* Declaration order for records already selected by the scan. */
static HirDefs order_defs(const HirUnit *u, const HirDefs *set) {
    HirDefs out = { 0 };

    for (uint32_t i = 0; i < u->items.n; i++)
        if (defs_has(set, u->items.v[i]))
            defs_push(&out, u->items.v[i]);
    for (uint32_t i = 0; i < set->n; i++)
        if (!defs_has(&out, set->v[i]))
            defs_push(&out, set->v[i]);
    return out;
}

int sci_ct_closure(Sema *s, const HirUnit *u, HirDefs *out) {
    HirDefs hid = { 0 }, ord;

    if (!s || !u || !out)
        return 1;
    run_scan(s, u, &hid, NULL);
    ord = order_defs(u, &hid);
    defs_free(&hid);
    *out = ord;
    return 0;
}

int sci_ct_hidden_exports(Sema *s, const HirUnit *u, HirDefs *out) {
    HirDefs seen = { 0 }, ord;

    if (!s || !u || !out)
        return 1;
    run_scan(s, u, NULL, &seen);
    ord = order_defs(u, &seen);
    defs_free(&seen);
    *out = ord;
    return 0;
}

/* Append every compile-time record of `@decls`: a ctfn record per reached
 * comptime fn, a const record with its value per reached private const, then the
 * hidden exports. Public const records belong to the general declaration
 * writer, which uses sci_const_record for their value. */
int sci_write_ct_records(SciCtx *cx, const HirUnit *u, Sb *out) {
    HirDefs seen = { 0 }, hid = { 0 };
    HirDefs ord;

    if (!cx || !u || !out)
        return 1;
    run_scan(cx->s, u, &seen, &hid);

    ord = order_defs(u, &seen);
    for (uint32_t i = 0; i < ord.n; i++) {
        HirDef *d = ord.v[i];
        SexpNode *r = NULL;

        if (d->kind == DK_CTFN)
            r = sci_ctfn_record(cx, d);
        else if (d->kind == DK_CONST && !(d->flags & DF_PUB))
            r = sci_const_record(cx, d);
        if (r) {
            sexp_write_canonical(out, r);
            sb_putc(out, '\n');
        }
    }
    defs_free(&ord);

    ord = order_defs(u, &hid);
    for (uint32_t i = 0; i < ord.n; i++) {
        SexpNode *r = sci_hidden_export_record(cx, ord.v[i]);

        sexp_write_canonical(out, r);
        sb_putc(out, '\n');
    }
    defs_free(&ord);

    defs_free(&seen);
    defs_free(&hid);
    return 0;
}
