#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

static const Node *one_stmt(Parser *p) {
    Recover r;
    const Node *n;

    p_rec_push(p, &r, SYNC_STMT, p->close && p->close[p->i - 1] != UINT32_MAX ? p->close[p->i - 1] : UINT32_MAX);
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
    NodeBuf stmts = { 0 };
    Node *n;

    p_enter(p);
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
        uint32_t start = p->i;
        const Node *s = one_stmt(p);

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

const Node *p_fn_body(Parser *p) {
    return p_block(p);
}
