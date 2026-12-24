#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

/* CLOSE is the index of the `}` that ends the block this statement belongs to
 * (UINT32_MAX outside a block). It used to be derived from `p->close[p->i-1]`
 * — the partner of the previous token — which is the block's `{` for the first
 * statement but the previous statement's last token after that: a `;` or `)`
 * whose partner (or lack of one) has nothing to do with the block, so a failed
 * statement could recover short of its own end (SY-H8). */
static const Node *one_stmt(Parser *p, uint32_t close) {
    Recover r;
    const Node *n;

    p_rec_push(p, &r, SYNC_STMT, close);
    if (setjmp(r.jb) == 0) {
        n = p_stmt(p);
        p_rec_pop(p, &r);
        return n;
    }
    (void)p_recover(p, &r);
    return NULL;
}

const Node *p_block(Parser *p) {
    const Token *t = p_expect(p, P_LBRACE);
    uint32_t close = p->close ? p->close[p->i - 1] : UINT32_MAX;
    NodeBuf stmts = { 0 };
    Node *n;

    p_enter(p);
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
        uint32_t start = p->i;
        const Node *s;

        if (p->item_block && p_import_ahead(p))
            s = p_import(p);
        else
            s = one_stmt(p, close);

        if (p->i == start)
            p_take(p);
        if (s)
            p_buf_push(p, &stmts, s);
    }
    p_expect(p, P_RBRACE);
    n = p_node(p, NK_BLOCK, t);
    if (stmts.n) {
        Node *last = (Node *)stmts.v[stmts.n - 1];

        if (last->kind == NK_EXPR_STMT && last->a && (last->flags & NF_TAIL)) {
            n->a = last->a;
            ((Node *)n->a)->flags |= NF_TAIL;
            stmts.n--;
        }
    }
    n->list = p_freeze(p, &stmts);
    p_leave(p);
    return p_end(p, n);
}

const Node *p_item_block(Parser *p) {
    bool save = p->item_block != 0;
    const Node *n;

    p->item_block = 1;
    n = p_block(p);
    p->item_block = save ? 1 : 0;
    return n;
}

const Node *p_fn_body(Parser *p) {
    return p_block(p);
}
