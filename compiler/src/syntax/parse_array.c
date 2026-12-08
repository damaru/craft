#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

const Node *p_array_lit(Parser *p) {
    const Token *t = p_expect(p, P_LBRACK);
    NodeBuf elems = { 0 };
    Node *n;

    while (!p_at(p, P_RBRACK) && !p_at(p, P_DOTDOT) && p_peek(p)->kind != TK_EOF) {
        p_buf_push(p, &elems, p_expr(p));
        if (!p_accept(p, P_COMMA))
            break;
    }
    n = p_node(p, NK_ARRAY_LIT, t);
    if (p_accept(p, P_DOTDOT))
        n->flags |= NF_ZERO_FILL;
    p_expect(p, P_RBRACK);
    n->list = p_freeze(p, &elems);
    return p_end(p, n);
}

const Node *p_dyn_literal(Parser *p) {
    const Token *t = p_take(p);
    Node *n;

    if (t->sym == ast_words(p->ast)->list) {
        NodeBuf elems = { 0 };

        n = p_node(p, NK_DYN_LIST, t);
        p_expect(p, P_LBRACK);
        while (!p_at(p, P_RBRACK) && p_peek(p)->kind != TK_EOF) {
            p_buf_push(p, &elems, p_expr(p));
            if (!p_accept(p, P_COMMA))
                break;
        }
        p_expect(p, P_RBRACK);
        n->list = p_freeze(p, &elems);
    } else {
        NodeBuf entries = { 0 };

        n = p_node(p, NK_DYN_MAP, t);
        p_expect(p, P_LBRACE);
        while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
            const Token *et = p_peek(p);
            Node *e = p_node(p, NK_MAP_ENTRY, et);

            e->a = p_expr(p);
            p_expect(p, P_COLON);
            e->b = p_expr(p);
            p_buf_push(p, &entries, p_end(p, e));
            if (!p_accept(p, P_COMMA))
                break;
        }
        p_expect(p, P_RBRACE);
        n->list = p_freeze(p, &entries);
    }
    return p_end(p, n);
}
