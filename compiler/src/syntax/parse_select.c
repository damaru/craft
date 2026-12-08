#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

static bool word_is(Parser *p, Sym word) {
    return p_at_word(p, word);
}

static const Node *select_arm(Parser *p) {
    const Token *t = p_peek(p);
    Node *n = p_node(p, NK_SELECT_ARM, t);

    if (p_peek(p)->kind == TK_IDENT && p_peekn(p, 1)->kind == TK_PUNCT &&
        p_peekn(p, 1)->id == P_ASSIGN) {
        n->a = p_pattern(p);
        p_take(p);
    }
    if (p_accept_kw(p, KW_DEFAULT)) {
        n->aux = SEL_DEFAULT;
        p_expect(p, P_FATARROW);
        n->c = p_block(p);
        return p_end(p, n);
    }
    if (word_is(p, ast_words(p->ast)->timeout)) {
        p_take(p);
        n->aux = SEL_TIMEOUT;
        p_expect(p, P_LPAREN);
        n->b = p_expr(p);
        p_expect(p, P_RPAREN);
    } else if (word_is(p, ast_words(p->ast)->cancelled)) {
        p_take(p);
        n->aux = SEL_CANCELLED;
    } else {
        n->aux = SEL_OP;
        n->b = p_postfix(p);
    }
    p_expect(p, P_FATARROW);
    n->c = p_block(p);
    return p_end(p, n);
}

const Node *p_select(Parser *p) {
    const Token *t = p_take(p);
    Node *n = p_node(p, NK_SELECT, t);
    NodeBuf arms = { 0 };

    p_expect(p, P_LBRACE);
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF)
        p_buf_push(p, &arms, select_arm(p));
    p_expect(p, P_RBRACE);
    n->list = p_freeze(p, &arms);
    return p_end(p, n);
}
