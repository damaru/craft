#include "meta_tok.h"

#include <string.h>

#include "ct_int.h"
#include "meta_types.h"
#include "sema/sema.h"
#include "syntax/tok.h"
#include "token_int.h"

/* token_kind returns the TokenKind enum variant (std/meta.craft), the way
 * category returns Cat (meta_cat.c put_cat).  CtTokKind (token_int.h) is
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
}
