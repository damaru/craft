#include "meta_tok.h"

#include <string.h>

#include "ct_int.h"
#include "meta_types.h"
#include "sema/sema.h"
#include "syntax/tok.h"
#include "token_int.h"

/* token_kind returns the TokenKind enum variant (std/meta.sc), the way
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

void ct_register_meta_tok(void) {
    (void)ct_register_intrinsic("std/meta", "token_kind", bi_token_kind);
    (void)ct_register_intrinsic("std/meta", "children", bi_children);
    (void)ct_register_intrinsic("std/meta", "ident_text", bi_ident_text);
    (void)ct_register_intrinsic("std/meta", "literal_text", bi_literal_text);
}
