#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

const Node *p_decreases(Parser *p) {
    if (!p_at_word(p, ast_words(p->ast)->decreases))
        return NULL;
    p_take(p);
    return p_expr(p);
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

    if (p_peek(p)->kind == TK_IDENT && p_peekn(p, 1)->kind == TK_KW &&
        p_peekn(p, 1)->id == KW_IN) {
        n = p_node(p, NK_FOR_IN, t);
        n->name = p_take(p)->sym;
        p_take(p);
        n->a = p_cond_expr(p);
        n->e = p_decreases(p);
        n->b = p_block(p);
        return p_end(p, n);
    }

    n = p_node(p, NK_FOR_C, t);
    if (p_at(p, P_SEMI)) {
        p_take(p);
    } else {
        n->a = p_stmt(p);
    }
    if (!p_at(p, P_SEMI))
        n->b = p_cond_expr(p);
    p_expect(p, P_SEMI);
    if (!p_at(p, P_LBRACE))
        n->c = p_stmt(p);
    n->d = p_block(p);
    return p_end(p, n);
}
