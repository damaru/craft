#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

static bool type_after_close(Parser *p) {
    uint32_t close;

    if (!p->close || (p_peek(p)->kind != TK_PUNCT ||
                      (p_peek(p)->id != P_LBRACK && p_peek(p)->id != P_LPAREN)))
        return false;
    close = p->close[p->i];
    return close != UINT32_MAX && close + 1 < p->n && p_type_start(&p->t[close + 1]);
}

const Node *p_arg_term(Parser *p) {
    uint8_t saved = p->allow_assign;
    const Node *e;

    if (type_after_close(p) ||
        (p_peek(p)->kind == TK_PUNCT && p_peek(p)->id == P_LPAREN &&
         p->close && p->close[p->i] != UINT32_MAX && p->close[p->i] + 1 < p->n &&
         p->t[p->close[p->i] + 1].kind == TK_PUNCT && p->t[p->close[p->i] + 1].id == P_ARROW) ||
        (p_peek(p)->kind == TK_PUNCT && p_peek(p)->id == P_LBRACK &&
         p_peekn(p, 1)->kind == TK_PUNCT && p_peekn(p, 1)->id == P_RBRACK) ||
        p_peek(p)->kind == TK_UNDERSCORE ||
        ((p_peek(p)->kind == TK_PUNCT && (p_peek(p)->id == P_AMP || p_peek(p)->id == P_CARET)) &&
         p_peekn(p, 1)->kind == TK_PUNCT && p_peekn(p, 1)->id == P_LBRACK)) {
        const Token *t = p_peek(p);
        Node *ta = p_node(p, NK_TYPE_ARG, t);

        ta->a = p_type(p);
        return p_end(p, ta);
    }
    p->allow_assign = 0;
    e = p_expr(p);
    p->allow_assign = saved;
    return e;
}

NodeList p_args(Parser *p) {
    NodeBuf out = { 0 };

    if (!p_at(p, P_RPAREN))
        for (;;) {
            p_buf_push(p, &out, p_arg_term(p));
            if (!p_accept(p, P_COMMA) || p_at(p, P_RPAREN))
                break;
        }
    p_expect(p, P_RPAREN);
    return p_freeze(p, &out);
}
