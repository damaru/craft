#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

const Node *p_block(Parser *p) {
    const Token *t = p_expect(p, P_LBRACE);
    NodeBuf stmts = { 0 };
    Node *n;

    p_enter(p);
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
        const Node *s = p_stmt(p);

        if (s)
            p_buf_push(p, &stmts, s);
    }
    p_expect(p, P_RBRACE);
    n = p_node(p, NK_BLOCK, t);
    n->list = p_freeze(p, &stmts);
    p_leave(p);
    return p_end(p, n);
}

const Node *p_fn_body(Parser *p) {
    return p_block(p);
}
