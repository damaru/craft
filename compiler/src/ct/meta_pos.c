#include "meta_pos.h"

#include <string.h>

#include "ct_int.h"
#include "sema/sema.h"
#include "srcmap.h"
#include "syntax/lexer.h"
#include "token_int.h"

static uint32_t trim_eof(const Token *v, uint32_t n) {
    while (n && v[n - 1].kind == TK_EOF)
        n--;
    return n;
}

static int bill(CtCtx *cx, size_t n, Pos at) {
    if (ct_step(cx, at))
        return 1;
    for (size_t i = 0; i < n / 64; i++)
        if (ct_step(cx, at))
            return 1;
    return 0;
}

static int bi_column(CtCtx *cx, const CtCall *call, CtVal *out) {
    uint32_t col = 1;
    Pos at = ct_call_site_pos(cx, call);

    if (at.file) {
        LineCol lc = srcmap_linecol(cx->sema->map, at);

        col = lc.col;
    }
    out->k = CV_INT;
    out->bits = 32;
    out->sgn = false;
    out->as.i = col;
    return 0;
}

/* A parsed node's own span can be narrower than its text (a binary expression
 * starts at its operator), so take the edge of every node in the subtree for
 * the node's file.  A node whose child comes from another file is rendered
 * only for this file's part. */
typedef struct Bounds { FileId file; uint32_t lo, hi; } Bounds;

static void span_edge(const Node *n, const char *slot, void *ud) {
    Bounds *b = ud;

    (void)slot;
    if (!n || n->span.file != b->file)
        return;
    if (n->span.lo < b->lo)
        b->lo = n->span.lo;
    if (n->span.hi > b->hi)
        b->hi = n->span.hi;
    ast_children(n, span_edge, ud);
}

static Bounds bounds_of(const Node *node) {
    Bounds b = { node->span.file, node->span.lo, node->span.hi };

    ast_children(node, span_edge, &b);
    return b;
}

Pos ct_meta_text_pos(const Node *node) {
    Bounds b;

    if (!node)
        return (Pos){ 0, 0 };
    b = bounds_of(node);
    return (Pos){ b.file, b.lo };
}

/* Source text of a node that carries no token run: re-lex its file and keep
 * the tokens inside the subtree's span, so comments vanish and the spacing
 * rules of ct_tok_text apply. */
static void render_span(Sb *out, Sema *s, const CtVal *v) {
    const Node *node = v->as.tok.node;
    Bounds b;
    TokVec tv;
    Token *keep;
    uint32_t ntok, i, n = 0;
    unsigned nerr = 0;
    CtVal tmp;

    if (!node || !node->span.file)
        return;
    b = bounds_of(node);
    if (b.hi <= b.lo)
        return;
    tv = lex_file(s->ast, b.file, &nerr);
    ntok = trim_eof(tv.v, tv.n);
    keep = arena_alloc(s->arena, (ntok ? ntok : 1) * sizeof *keep);
    for (i = 0; i < ntok; i++)
        if (tv.v[i].lo >= b.lo && tv.v[i].hi <= b.hi && tv.v[i].kind != TK_EOF)
            keep[n++] = tv.v[i];
    tmp = *v;
    tmp.as.tok.node = NULL;
    tmp.as.tok.toks = (TokSlice){ keep, n };
    ct_tok_text(out, s->ast, &tmp);
}

static int render(CtCtx *cx, const CtVal *v, CtVal *out) {
    Sb sb = { 0 };
    size_t n;
    int rc;

    if (!v || v->k != CV_TOKEN) {
        ct_trap(cx, 308, (Pos){ 0, 0 }, "text_of() needs a token argument");
        return 1;
    }
    /* A value from a splice or a quote may carry its tokens but no source. */
    if (trim_eof(v->as.tok.toks.v, v->as.tok.toks.n))
        ct_tok_text(&sb, cx->sema->ast, v);
    else
        render_span(&sb, cx->sema, v);
    n = sb_len(&sb);
    rc = bill(cx, n, v->as.tok.pos);
    if (!rc) {
        char *b = arena_alloc(cx->sema->arena, n + 1);

        if (n)
            memcpy(b, sb_str(&sb), n);
        b[n] = 0;
        out->k = CV_STR;
        out->as.s.p = b;
        out->as.s.n = n;
    }
    sb_free(&sb);
    return rc;
}

int ct_meta_text_of(CtCtx *cx, const CtVal *v, CtVal *out) {
    return render(cx, v, out);
}

static int bi_text_of(CtCtx *cx, const CtCall *call, CtVal *out) {
    if (!call->nargs || !call->args[0]) {
        ct_trap(cx, 601, call->pos, "text_of() needs an argument");
        return 1;
    }
    return render(cx, call->args[0], out);
}

void ct_register_meta_pos(void) {
    (void)ct_register_intrinsic("std/meta", "column", bi_column);
    (void)ct_register_intrinsic("std/meta", "text_of", bi_text_of);
}
