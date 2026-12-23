#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

const Node *p_decreases(Parser *p) {
    if (!p_at_word(p, ast_words(p->ast)->decreases))
        return NULL;
    p_take(p);
    return p_cond_expr(p);
}

const Node *p_while(Parser *p) {
    const Token *t = p_expect_kw(p, KW_WHILE);
    Node *n = p_node(p, NK_WHILE, t);

    n->a = p_cond_expr(p);
    n->e = p_decreases(p);
    n->b = p_block(p);
    return p_end(p, n);
}

const Node *p_for(Parser *p) {
    const Token *t = p_expect_kw(p, KW_FOR);
    Node *n;
    const Node *binder;

    if (p_at(p, P_LPAREN) && p_peekn(p, 1)->kind == TK_KW &&
        p_peekn(p, 1)->id == KW_VAR)
        p_unexpected(p, "a for-in binding ('for x in ...')");
    n = p_node(p, NK_FOR_IN, t);
    binder = p_binder(p);
    if (!(p_peek(p)->kind == TK_KW && p_peek(p)->id == KW_IN))
        p_unexpected(p, "'in' after the for-loop binder");
    n->c = binder;
    if (binder && binder->kind == NK_PAT_BIND)
        n->name = binder->name;
    p_take(p);
    n->a = p_cond_expr(p);
    if (p_at(p, P_DOTDOT) || p_at(p, P_DOTDOTEQ)) {
        Node *r = p_node(p, NK_RANGE, p_peek(p));

        if (p_accept(p, P_DOTDOTEQ))
            r->flags |= NF_INCL;
        else
            p_take(p);
        r->a = n->a;
        r->b = p_cond_expr(p);
        n->a = p_end(p, r);
    }
    n->e = p_decreases(p);
    n->b = p_block(p);
    return p_end(p, n);
}
