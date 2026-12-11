#include "rest.h"

#include <string.h>

#include "ct_int.h"
#include "token_int.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "syntax/parser.h"

static const char *one_name(Sema *s, const Node *ty) {
    if (!ty || ty->kind != NK_PATH || ty->list.n > 1)
        return NULL;
    return intern_str(s->in, ty->name, NULL);
}

/* The refinements of spec/lib/meta.md §5.8; `token` is the unrefined form. */
int ct_cat_from_name(const char *n) {
    if (!n)
        return CT_REST_NONE;
    if (strcmp(n, "token") == 0)
        return CT_REST_TOKEN;
    if (strcmp(n, "expr") == 0)
        return PC_EXPR;
    if (strcmp(n, "type") == 0)
        return PC_TYPE;
    if (strcmp(n, "stmt") == 0)
        return PC_STMT;
    if (strcmp(n, "decl") == 0)
        return PC_ITEM;
    if (strcmp(n, "pattern") == 0)
        return PC_PATTERN;
    if (strcmp(n, "block") == 0)
        return PC_BLOCK;
    if (strcmp(n, "ident") == 0)
        return PC_IDENT;
    return CT_REST_NONE;
}

const char *ct_cat_name(int cat) {
    if (cat == CT_REST_TOKEN) return "token";
    if (cat == PC_EXPR) return "expr";
    if (cat == PC_TYPE) return "type";
    if (cat == PC_STMT) return "stmt";
    if (cat == PC_ITEM) return "decl";
    if (cat == PC_PATTERN) return "pattern";
    if (cat == PC_BLOCK) return "block";
    if (cat == PC_IDENT) return "ident";
    return NULL;
}

int ct_rest_cat_ast(Sema *s, const Node *ty) {
    return ct_cat_from_name(one_name(s, ty));
}

bool ct_rest_is(const HirDef *param) {
    return param && param->kind == DK_PARAM && (param->flags & DF_REST);
}

int ct_rest_cat(Sema *s, const HirDef *param) {
    int c;

    if (!s || !ct_rest_is(param))
        return CT_REST_NONE;
    if (param->ast && param->ast->a)
        return ct_rest_cat_ast(s, param->ast->a);
    c = CT_CAT_FLAGS_GET(param->flags2);
    return c != CT_REST_NONE ? c : CT_REST_NONE;
}

/* A parameter that came through an interface has no AST.  The category is
 * stored in flags2 by the reader; failing that, `token` is the one category
 * that survives because it IS a type. */
static int cat_from_type(Sema *s, const Type *t) {
    const HirDef *d;
    const char *n;

    if (!t || t->kind != TY_ADT || !t->decl)
        return CT_REST_NONE;
    d = t->decl;
    if (!d->name)
        return CT_REST_NONE;
    n = intern_str(s->in, d->name, NULL);
    return n && strcmp(n, "token") == 0 ? CT_REST_TOKEN : CT_REST_NONE;
}

static int cat_from_hirty(Sema *s, const HirTy *t) {
    const char *n;

    if (!t || t->kind != HT_NAME || !t->def || !t->def->name)
        return CT_REST_NONE;
    n = intern_str(s->in, t->def->name, NULL);
    return n && strcmp(n, "token") == 0 ? CT_REST_TOKEN : CT_REST_NONE;
}

int ct_param_cat(Sema *s, const HirDef *param) {
    int c;

    if (!s || !param || param->kind != DK_PARAM)
        return CT_REST_NONE;
    if (param->ast && param->ast->a)
        return ct_rest_cat_ast(s, param->ast->a);
    c = CT_CAT_FLAGS_GET(param->flags2);
    if (c != CT_REST_NONE)
        return c;
    c = cat_from_hirty(s, param->as.local.ty);
    return c != CT_REST_NONE ? c : cat_from_type(s, param->ty);
}

void ct_rest_check(Sema *s, HirDef *fn) {
    uint32_t n, i;

    if (!s || !fn)
        return;
    n = fn->as.fn.params.n;
    for (i = 0; i < n; i++) {
        HirDef *p = fn->as.fn.params.v[i];

        if (!ct_rest_is(p))
            continue;
        /* M1's parser already reports E117 for every rest parameter outside
         * `fn @`, including requirement operations and closures; only the
         * non-last position inside `fn @` is still unreported. */
        if (fn->kind != DK_CTFN)
            continue;
        if (i + 1 != n)
            sema_diag(s, SEV_ERROR, 117, p->pos, 0,
                      "rest parameter '%s' must be the last parameter",
                      intern_str(s->in, p->name, NULL));
    }
}

const CtVal *ct_rest_bind(CtCtx *cx, HirDef *param, const CtRestArg *args, uint32_t n,
                          Pos call) {
    CtVal *slice, *elems;
    int cat;

    (void)call;
    if (!cx || !ct_rest_is(param))
        return NULL;
    cat = ct_rest_cat(cx->sema, param);
    if (cat == CT_REST_NONE)
        return NULL;
    slice = ctv_new(cx, CV_SLICE);
    elems = arena_alloc(cx->sema->arena, (n ? n : 1) * sizeof *elems);
    for (uint32_t i = 0; i < n; i++) {
        const Node *node = NULL;

        if (cat != CT_REST_TOKEN) {
            node = ct_quote_parse_toks(cx->sema, args[i].toks.v, args[i].toks.n, cat,
                                       args[i].pos, (int)i);
            if (!node)
                return NULL;
        }
        elems[i] = *ct_tok_new(cx, node, args[i].toks,
                               cat == CT_REST_TOKEN ? PC_ARGS : cat,
                               args[i].hyg, args[i].pos);
    }
    slice->as.arr.v = elems;
    slice->as.arr.n = n;
    ct_bind(cx, param, slice);
    return slice;
}

static ParseCat elem_cat(ParseCat c) {
    switch (c) {
    case PC_ITEMS: return PC_ITEM;
    case PC_STMTS: case PC_BLOCK: return PC_STMT;
    case PC_TYPE_ARGS: return PC_TYPE;
    default: return PC_EXPR;
    }
}

int ct_rest_splice(Sema *s, const CtVal *slice, int cat, Pos at, NodeList *out) {
    ParseCat ec = elem_cat((ParseCat)cat);
    const Node **v;
    size_t n = 0;

    if (!s || !out)
        return 1;
    memset(out, 0, sizeof *out);
    if (!slice)
        return 0;
    if (slice->k == CV_SLICE || slice->k == CV_ARRAY || slice->k == CV_TUPLE)
        n = slice->as.arr.n;
    else
        return 1;
    v = arena_alloc(s->arena, (n ? n : 1) * sizeof *v);
    for (size_t i = 0; i < n; i++) {
        const CtVal *el = &slice->as.arr.v[i];
        const Node *node;

        if (el->k != CV_TOKEN)
            return 1;
        node = el->as.tok.node;
        if (!node) {
            node = ct_quote_parse_toks(s, el->as.tok.toks.v, el->as.tok.toks.n, ec, at,
                                       (int)i);
            if (!node)
                return 1;
        }
        v[out->n++] = node;
    }
    out->v = v;
    return 0;
}
