#include "meta_tok.h"

#include <string.h>

#include "ct_int.h"
#include "meta_types.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "syntax/ast_priv.h"
#include "syntax/tok.h"
#include "token_int.h"

/* token_kind returns the TokenKind enum variant (std/meta.craft), the way
 * category returns Cat (meta_cat.c put_cat). CtTokKind (token_int.h) is
 * already in TokenKind declaration order -- Ident, Literal, Keyword,
 * Punct, Group, Expr, Stmt, Decl, Type, Pattern, Block -- and ct_tok_kind
 * applies the §5.8 leaf-wins rule, so the variant index is the CtTokKind
 * value itself. */

static const CtVal *arg1(const CtCall *call) {
    return call && call->nargs ? call->args[0] : NULL;
}

static int need_tok(CtCtx *cx, const CtCall *call, const CtVal **v, const char *who) {
    *v = arg1(call);
    if (!*v || (*v)->k != CV_TOKEN) {
        ct_trap(cx, 308, call->pos, "%s() needs a token argument", who);
        return 1;
    }
    return 0;
}

static void put_str(CtCtx *cx, CtVal *out, const char *p, size_t n) {
    char *b = arena_alloc(cx->sema->arena, n + 1);

    if (n)
        memcpy(b, p, n);
    b[n] = 0;
    out->k = CV_STR;
    out->as.s.p = b;
    out->as.s.n = n;
}

/* One step plus one per 64 bytes returned (§5.8 fuel rule). */
static int text_steps(CtCtx *cx, Pos at, size_t n) {
    if (ct_step(cx, at))
        return 1;
    for (size_t i = 0; i < n / 64; i++)
        if (ct_step(cx, at))
            return 1;
    return 0;
}


static int tok_text(CtCtx *cx, const CtVal *v, Pos at, CtVal *out) {
    Sb sb = { 0 };
    size_t n;
    int rc;

    ct_tok_text(&sb, cx->sema->ast, v);
    n = sb_len(&sb);
    rc = text_steps(cx, at, n);
    if (!rc)
        put_str(cx, out, sb_str(&sb), n);
    sb_free(&sb);
    return rc;
}

static int bi_token_kind(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v;

    if (need_tok(cx, call, &v, "token_kind"))
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    out->k = CV_ENUM;
    out->as.agg.def = ct_meta_decl(cx->sema, "TokenKind");
    out->as.agg.variant = (uint32_t)ct_tok_kind(v);
    out->as.agg.n = 0;
    out->as.agg.v = NULL;
    return 0;
}

static int bi_children(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v;
    CtVal *elems;
    uint32_t n, i;

    if (need_tok(cx, call, &v, "children"))
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    n = ct_tok_nchild(v);
    elems = arena_alloc(cx->sema->arena, (n ? n : 1) * sizeof *elems);
    for (i = 0; i < n; i++) {
        CtVal *c = ct_tok_child(cx, v, i);

        if (!c) {
            n = i;
            break;
        }
        elems[i] = *c;
        if (ct_step(cx, call->pos))
            return 1;
    }
    out->k = CV_SLICE;
    out->as.arr.v = elems;
    out->as.arr.n = n;
    return 0;
}

static int bi_ident_text(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v;

    if (need_tok(cx, call, &v, "ident_text"))
        return 1;
    if (ct_tok_kind(v) != CTK_IDENT) {
        ct_trap(cx, 607, call->pos, "ident_text() needs an identifier token");
        return 1;
    }
    return tok_text(cx, v, call->pos, out);
}

static int bi_literal_text(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v;

    if (need_tok(cx, call, &v, "literal_text"))
        return 1;
    if (ct_tok_kind(v) != CTK_LITERAL) {
        ct_trap(cx, 607, call->pos, "literal_text() needs a literal token");
        return 1;
    }
    return tok_text(cx, v, call->pos, out);
}

static const CtVal *arg_at(const CtCall *call, uint32_t i) {
    return call && i < call->nargs ? call->args[i] : NULL;
}

static CtVal *need_tokens(CtCtx *cx, const CtCall *call, uint32_t i, const char *who) {
    const CtVal *v = arg_at(call, i);

    if (!v || v->k != CV_TOKBUF) {
        ct_trap(cx, 308, call->pos, "%s() needs a Tokens argument", who);
        return NULL;
    }
    return (CtVal *)(void *)v;
}

static int tokbuf_push(CtCtx *cx, CtVal *buf, const CtVal *el, Pos at) {
    CtVal *copy;

    if (ct_step(cx, at))
        return 1;
    if (ct_expand_charge_nodes(cx->sema, 1, cx->fn ? cx->fn->name : 0, at))
        return 1;
    if (buf->as.tokbuf.n == buf->as.tokbuf.cap) {
        size_t ncap = base_cap_grow(buf->as.tokbuf.cap, buf->as.tokbuf.n + 1,
                                    sizeof(CtVal *), "Tokens.push");
        const CtVal **nv = arena_alloc(cx->sema->arena, ncap * sizeof *nv);

        if (buf->as.tokbuf.n)
            memcpy(nv, buf->as.tokbuf.v, buf->as.tokbuf.n * sizeof *nv);
        buf->as.tokbuf.v = nv;
        buf->as.tokbuf.cap = ncap;
    }
    copy = arena_alloc(cx->sema->arena, sizeof *copy);
    *copy = *el;
    buf->as.tokbuf.v[buf->as.tokbuf.n++] = copy;
    return 0;
}

static int bi_tokens_new(CtCtx *cx, const CtCall *call, CtVal *out) {
    (void)call;
    if (ct_step(cx, call->pos))
        return 1;
    out->k = CV_TOKBUF;
    out->as.tokbuf.v = NULL;
    out->as.tokbuf.n = 0;
    out->as.tokbuf.cap = 0;
    return 0;
}

static int bi_tokens_push(CtCtx *cx, const CtCall *call, CtVal *out) {
    CtVal *self = need_tokens(cx, call, 0, "Tokens.push");
    const CtVal *t = arg_at(call, 1);

    out->k = CV_VOID;
    if (!self)
        return 1;
    if (!t || t->k != CV_TOKEN) {
        ct_trap(cx, 308, call->pos, "Tokens.push() needs a token argument");
        return 1;
    }
    if (tokbuf_push(cx, self, t, call->pos))
        return 1;
    return 0;
}

static int bi_tokens_extend(CtCtx *cx, const CtCall *call, CtVal *out) {
    CtVal *self = need_tokens(cx, call, 0, "Tokens.extend");
    CtVal *other = need_tokens(cx, call, 1, "Tokens.extend");
    size_t on, i;
    const CtVal **snap;

    out->k = CV_VOID;
    if (!self || !other)
        return 1;
    on = other->as.tokbuf.n;
    snap = on ? arena_alloc(cx->sema->arena, on * sizeof *snap) : NULL;
    for (i = 0; i < on; i++)
        snap[i] = other->as.tokbuf.v[i];
    for (i = 0; i < on; i++)
        if (tokbuf_push(cx, self, snap[i], call->pos))
            return 1;
    return 0;
}

static int bi_tokens_len(CtCtx *cx, const CtCall *call, CtVal *out) {
    CtVal *self = need_tokens(cx, call, 0, "Tokens.len");

    if (!self)
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    *out = *ctv_int(cx, (int64_t)self->as.tokbuf.n, 64, false);
    return 0;
}

static int bi_tokens_is_empty(CtCtx *cx, const CtCall *call, CtVal *out) {
    CtVal *self = need_tokens(cx, call, 0, "Tokens.is_empty");

    if (!self)
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    *out = *ctv_bool(cx, self->as.tokbuf.n == 0);
    return 0;
}

static int bi_tokens_as_slice(CtCtx *cx, const CtCall *call, CtVal *out) {
    CtVal *self = need_tokens(cx, call, 0, "Tokens.as_slice");
    CtVal *elems;
    size_t n, i;

    if (!self)
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    n = self->as.tokbuf.n;
    elems = arena_alloc(cx->sema->arena, (n ? n : 1) * sizeof *elems);
    for (i = 0; i < n; i++)
        elems[i] = *self->as.tokbuf.v[i];
    out->k = CV_SLICE;
    out->as.arr.v = elems;
    out->as.arr.n = n;
    return 0;
}

static int bi_block(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *body = arg_at(call, 0);
    TokSlice ts;
    Token *v;
    uint32_t n, i, w = 0;
    Token open, close;
    const Node *node;
    FileId file;
    uint32_t at;

    if (!body || body->k != CV_TOKEN) {
        ct_trap(cx, 308, call->pos, "block() needs a token argument");
        return 1;
    }
    if (ct_step(cx, call->pos))
        return 1;
    node = body->as.tok.node;
    ts = body->as.tok.toks;
    if (!ts.v && node && node->kind == NK_QUOTE && node->a && node->a->kind == NK_TOKTREE)
        ts = node->a->toks;
    if (!ts.v && node && node->kind == NK_TOKTREE)
        ts = node->toks;
    if (!ts.v) {
        if (node && node->kind == NK_BLOCK) {
            *out = *body;
            out->as.tok.cat = PC_BLOCK;
            return 0;
        }
        ct_trap(cx, 605, call->pos, "block() needs a quoted or parsed block body");
        return 1;
    }
    n = ts.n;
    while (n && ts.v[n - 1].kind == TK_EOF)
        n--;
    file = node && node->span.file ? node->span.file : body->as.tok.pos.file;
    at = node && node->span.file ? node->span.lo : body->as.tok.pos.off;
    memset(&open, 0, sizeof open);
    memset(&close, 0, sizeof close);
    open.kind = TK_PUNCT;
    open.id = P_LBRACE;
    open.file = file;
    open.lo = open.hi = at;
    close.kind = TK_PUNCT;
    close.id = P_RBRACE;
    close.file = file;
    close.lo = close.hi = node && node->span.file ? node->span.hi : at;
    v = arena_alloc(ast_arena(cx->sema->ast), (n + 2) * sizeof *v);
    v[w++] = open;
    for (i = 0; i < n; i++)
        v[w++] = ts.v[i];
    v[w++] = close;
    *out = *body;
    out->as.tok.toks = (TokSlice){ v, w };
    out->as.tok.cat = PC_BLOCK;
    return 0;
}


/* ---- item inspection (spec/proposals/item-and-derive-macros.md §5) ---- */

static const Node *item_arg_node(CtCtx *cx, const CtCall *call, const char *who) {
    const CtVal *v = arg1(call);
    const Node *n;

    if (!v || v->k != CV_TOKEN) {
        ct_trap(cx, 308, call->pos, "%s() needs an item argument", who);
        return NULL;
    }
    n = v->as.tok.node;
    if (n && n->kind == NK_QUOTE && n->a && n->a->kind == NK_TOKTREE) {
        n = ct_quote_try_toks(cx->sema, n->a->toks.v, n->a->toks.n, PC_ITEM);
    } else if (!n && v->as.tok.toks.v) {
        n = ct_quote_try_toks(cx->sema, v->as.tok.toks.v, v->as.tok.toks.n, PC_ITEM);
    }
    if (!n || n->kind == NK_SEQ) {
        ct_trap(cx, 607, call->pos, "%s(): the argument is not an item", who);
        return NULL;
    }
    return n;
}

static CtVal *item_agg_at(CtVal *v, size_t i) {
    return (CtVal *)(void *)&v->as.agg.v[i];
}

static CtVal *leaf_ident_tok(CtCtx *cx, Sym name, Pos pos) {
    Token *tk = arena_alloc(cx->sema->arena, sizeof *tk);
    Node *nd = arena_alloc(ast_arena(cx->sema->ast), sizeof *nd);

    memset(tk, 0, sizeof *tk);
    tk->kind = TK_IDENT;
    tk->sym = name;
    memset(nd, 0, sizeof *nd);
    nd->kind = NK_IDENT;
    nd->name = name;
    nd->span = (Span){ pos.file, pos.off, pos.off };
    nd->org = 0;
    return ct_tok_new(cx, nd, (TokSlice){ tk, 1 }, PC_IDENT, 0, pos);
}

static int bi_item_name(CtCtx *cx, const CtCall *call, CtVal *out) {
    const Node *n = item_arg_node(cx, call, "item_name");

    if (!n)
        return 1;
    if (!n->name) {
        ct_trap(cx, 607, call->pos, "item_name(): the item has no name");
        return 1;
    }
    if (ct_step(cx, call->pos))
        return 1;
    *out = *leaf_ident_tok(cx, n->name, node_pos(n));
    return 0;
}

static int bi_item_vis(CtCtx *cx, const CtCall *call, CtVal *out) {
    const Node *n = item_arg_node(cx, call, "item_vis");

    if (!n)
        return 1;
    if (ct_step(cx, call->pos))
        return 1;
    out->k = CV_ENUM;
    out->as.agg.def = ct_meta_decl(cx->sema, "Vis");
    out->as.agg.variant = (n->flags & NF_PUB) ? 0u : 1u;
    out->as.agg.n = 0;
    out->as.agg.v = NULL;
    return 0;
}

static int bi_fn_params(CtCtx *cx, const CtCall *call, CtVal *out) {
    const Node *n = item_arg_node(cx, call, "fn_params");
    CtVal *slice, *elems;
    uint32_t i, k = 0;

    if (!n)
        return 1;
    if (n->kind != NK_FN) {
        ct_trap(cx, 607, call->pos, "fn_params(): the argument is not a function");
        return 1;
    }
    elems = arena_alloc(cx->sema->arena, (n->list.n ? n->list.n : 1) * sizeof *elems);
    for (i = 0; i < n->list.n; i++) {
        const Node *p = n->list.v[i];
        CtVal *s;
        Pos pp = node_pos(p);

        if (!p || p->kind != NK_PARAM)
            continue;
        if (ct_step(cx, call->pos))
            return 1;
        s = ctv_new(cx, CV_STRUCT);
        s->as.agg.def = ct_meta_decl(cx->sema, "ParamTok");
        s->as.agg.n = 2;
        s->as.agg.v = arena_alloc(cx->sema->arena, 2 * sizeof *s->as.agg.v);
        *item_agg_at(s, 0) = p->name ? *leaf_ident_tok(cx, p->name, pp)
                                     : *ct_syntax_tok(cx, NULL, PC_IDENT, 0, pp);
        *item_agg_at(s, 1) = p->a ? *ct_syntax_tok(cx, p->a, PC_TYPE, 0, node_pos(p->a))
                                  : *ct_syntax_tok(cx, NULL, PC_TYPE, 0, pp);
        elems[k++] = *s;
    }
    slice = ctv_new(cx, CV_SLICE);
    slice->as.arr.v = elems;
    slice->as.arr.n = k;
    *out = *slice;
    return 0;
}

static int bi_fn_ret(CtCtx *cx, const CtCall *call, CtVal *out) {
    const Node *n = item_arg_node(cx, call, "fn_ret");

    if (!n)
        return 1;
    if (n->kind != NK_FN) {
        ct_trap(cx, 607, call->pos, "fn_ret(): the argument is not a function");
        return 1;
    }
    if (ct_step(cx, call->pos))
        return 1;
    *out = n->b ? *ct_syntax_tok(cx, n->b, PC_TYPE, 0, node_pos(n->b))
                : *ct_syntax_tok(cx, NULL, PC_TYPE, 0, node_pos(n));
    return 0;
}

static int bi_fn_body(CtCtx *cx, const CtCall *call, CtVal *out) {
    const Node *n = item_arg_node(cx, call, "fn_body");

    if (!n)
        return 1;
    if (n->kind != NK_FN) {
        ct_trap(cx, 607, call->pos, "fn_body(): the argument is not a function");
        return 1;
    }
    if (ct_step(cx, call->pos))
        return 1;
    *out = n->c ? *ct_syntax_tok(cx, n->c, PC_BLOCK, 0, node_pos(n->c))
                : *ct_syntax_tok(cx, NULL, PC_BLOCK, 0, node_pos(n));
    return 0;
}

static Sym tok_ident_sym(const CtVal *v) {
    if (!v || v->k != CV_TOKEN)
        return 0;
    if (v->as.tok.node && v->as.tok.node->kind == NK_IDENT)
        return v->as.tok.node->name;
    if (v->as.tok.toks.n && v->as.tok.toks.v &&
        v->as.tok.toks.v[0].kind == TK_IDENT)
        return v->as.tok.toks.v[0].sym;
    return 0;
}

/* meta.variant_pattern(T, variant, binders): build a variant pattern for an
 * enum T with one binder per payload field from a Tokens sequence. Dynamic
 * arms need a pattern whose variant path is not known until expansion. */
static int bi_variant_pattern(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *tv, *vv, *bv;
    const HirTy *ht;
    const HirDef *ed;
    Sym var, full;
    Node *path, *pat;
    char buf[256];
    const char *en, *vn;
    Arena *a;

    if (call->nargs < 3) {
        ct_trap(cx, 308, call->pos, "variant_pattern() needs three arguments");
        return 1;
    }
    tv = call->args[0];
    vv = call->args[1];
    bv = call->args[2];
    if (!tv || tv->k != CV_TYPE || !tv->as.ty) {
        ct_trap(cx, 308, call->pos, "variant_pattern() needs a type argument");
        return 1;
    }
    ht = tv->as.ty;
    ed = ht->kind == HT_NAME ? ht->def : NULL;
    if (!ed || ed->kind != DK_ENUM) {
        ct_trap(cx, 607, call->pos, "variant_pattern(): the type is not an enum");
        return 1;
    }
    var = tok_ident_sym(vv);
    if (!var) {
        ct_trap(cx, 607, call->pos, "variant_pattern() needs a variant identifier");
        return 1;
    }
    if (!bv || bv->k != CV_TOKBUF) {
        ct_trap(cx, 308, call->pos, "variant_pattern() needs binder Tokens");
        return 1;
    }
    if (ct_step(cx, call->pos))
        return 1;
    en = intern_str(cx->sema->in, ed->name, NULL);
    vn = intern_str(cx->sema->in, var, NULL);
    snprintf(buf, sizeof buf, "%s.%s", en ? en : "?", vn ? vn : "?");
    full = intern(cx->sema->in, buf, strlen(buf));
    a = ast_arena(cx->sema->ast);
    {
        Span sp = { call->pos.file, call->pos.off, call->pos.off };

        path = ast_alloc(cx->sema->ast, NK_PATH, sp);
        path->name = full;
        {
            const Node **segs = arena_alloc(a, 2 * sizeof *segs);
            Node *s0 = ast_alloc(cx->sema->ast, NK_IDENT, sp);
            Node *s1 = ast_alloc(cx->sema->ast, NK_IDENT, sp);

            s0->name = ed->name;
            s1->name = var;
            segs[0] = s0;
            segs[1] = s1;
            path->list = (NodeList){ segs, 2 };
        }
        pat = ast_alloc(cx->sema->ast, NK_PAT_VARIANT, sp);
        pat->a = path;
    }
    if (bv->as.tokbuf.n == 0) {
        pat->flags |= NF_BARE;
    } else {
        const Node **kids = arena_alloc(a, bv->as.tokbuf.n * sizeof *kids);
        uint32_t i;

        for (i = 0; i < bv->as.tokbuf.n; i++) {
            Sym bname = tok_ident_sym(bv->as.tokbuf.v[i]);
            Node *bp;

            if (!bname) {
                ct_trap(cx, 607, call->pos, "variant_pattern(): binder is not an identifier");
                return 1;
            }
            bp = ast_alloc(cx->sema->ast, NK_PAT_BIND, path->span);
            bp->name = bname;
            kids[i] = bp;
            if (ct_step(cx, call->pos))
                return 1;
        }
        pat->list = (NodeList){ kids, bv->as.tokbuf.n };
    }
    *out = *ct_tok_new(cx, pat, (TokSlice){ NULL, 0 }, PC_PATTERN, 0, call->pos);
    return 0;
}

/* meta.variant_expr(T, variant): a path expression `T.Variant` for the
 * constructor of an enum variant. Built as one NK_PATH so sema resolves it
 * as an enum constructor instead of a field access on the type name. */
static int bi_variant_expr(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *tv, *vv;
    const HirTy *ht;
    const HirDef *ed;
    Sym var, full;
    char buf[256];
    const char *en, *vn;
    Node *path;
    Arena *a;

    if (call->nargs < 2) {
        ct_trap(cx, 308, call->pos, "variant_expr() needs two arguments");
        return 1;
    }
    tv = call->args[0];
    vv = call->args[1];
    if (!tv || tv->k != CV_TYPE || !tv->as.ty) {
        ct_trap(cx, 308, call->pos, "variant_expr() needs a type argument");
        return 1;
    }
    ht = tv->as.ty;
    ed = ht->kind == HT_NAME ? ht->def : NULL;
    if (!ed || ed->kind != DK_ENUM) {
        ct_trap(cx, 607, call->pos, "variant_expr(): the type is not an enum");
        return 1;
    }
    var = tok_ident_sym(vv);
    if (!var) {
        ct_trap(cx, 607, call->pos, "variant_expr() needs a variant identifier");
        return 1;
    }
    if (ct_step(cx, call->pos))
        return 1;
    en = intern_str(cx->sema->in, ed->name, NULL);
    vn = intern_str(cx->sema->in, var, NULL);
    snprintf(buf, sizeof buf, "%s.%s", en ? en : "?", vn ? vn : "?");
    full = intern(cx->sema->in, buf, strlen(buf));
    a = ast_arena(cx->sema->ast);
    {
        Span sp = { call->pos.file, call->pos.off, call->pos.off };

        path = ast_alloc(cx->sema->ast, NK_PATH, sp);
        path->name = full;
        {
            const Node **segs = arena_alloc(a, 2 * sizeof *segs);
            Node *s0 = ast_alloc(cx->sema->ast, NK_IDENT, sp);
            Node *s1 = ast_alloc(cx->sema->ast, NK_IDENT, sp);

            s0->name = ed->name;
            s1->name = var;
            segs[0] = s0;
            segs[1] = s1;
            path->list = (NodeList){ segs, 2 };
        }
    }
    *out = *ct_tok_new(cx, path, (TokSlice){ NULL, 0 }, PC_EXPR, 0, call->pos);
    return 0;
}

void ct_register_meta_tok(void) {
    (void)ct_register_intrinsic("std/meta", "token_kind", bi_token_kind);
    (void)ct_register_intrinsic("std/meta", "children", bi_children);
    (void)ct_register_intrinsic("std/meta", "ident_text", bi_ident_text);
    (void)ct_register_intrinsic("std/meta", "literal_text", bi_literal_text);
    (void)ct_register_intrinsic("std/meta", "Tokens.new", bi_tokens_new);
    (void)ct_register_intrinsic("std/meta", "Tokens.push", bi_tokens_push);
    (void)ct_register_intrinsic("std/meta", "Tokens.extend", bi_tokens_extend);
    (void)ct_register_intrinsic("std/meta", "Tokens.len", bi_tokens_len);
    (void)ct_register_intrinsic("std/meta", "Tokens.is_empty", bi_tokens_is_empty);
    (void)ct_register_intrinsic("std/meta", "Tokens.as_slice", bi_tokens_as_slice);
    (void)ct_register_intrinsic("std/meta", "block", bi_block);
    (void)ct_register_intrinsic("std/meta", "item_name", bi_item_name);
    (void)ct_register_intrinsic("std/meta", "item_vis", bi_item_vis);
    (void)ct_register_intrinsic("std/meta", "fn_params", bi_fn_params);
    (void)ct_register_intrinsic("std/meta", "fn_ret", bi_fn_ret);
    (void)ct_register_intrinsic("std/meta", "fn_body", bi_fn_body);
    (void)ct_register_intrinsic("std/meta", "variant_pattern", bi_variant_pattern);
    (void)ct_register_intrinsic("std/meta", "variant_expr", bi_variant_expr);
}
