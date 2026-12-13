#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

/* Is the group at the cursor the start of a type term?  For `[` the answer
 * needs more than "the next token starts a type": an array type is
 * `[const_expr] type`, so `[1, 2][0]` is a literal indexed (the comma is not
 * a const expression) and `[x][0]` is a literal indexed too (no element type
 * follows the bracket chain), while `[2][3]u8` is an array of arrays.  The
 * single-token test read `[1, 2][0]` as a type and then failed with
 * `E114: expected ], found ,` (SY-H6). */
static bool type_after_close(Parser *p) {
    uint32_t j = p->i;
    uint32_t close;

    if (!p->close || p_peek(p)->kind != TK_PUNCT)
        return false;
    if (p_peek(p)->id == P_LPAREN) {
        close = p->close[j];
        return close != UINT32_MAX && close + 1 < p->n && p_type_start(&p->t[close + 1]);
    }
    if (p_peek(p)->id != P_LBRACK)
        return false;
    for (;;) {
        uint32_t k;

        if (j >= p->n || p->t[j].kind != TK_PUNCT || p->t[j].id != P_LBRACK)
            break;
        close = p->close[j];
        if (close == UINT32_MAX)
            return false;
        for (k = j + 1; k < close; k++) {
            if (p->t[k].kind == TK_PUNCT &&
                (p->t[k].id == P_LPAREN || p->t[k].id == P_LBRACK || p->t[k].id == P_LBRACE)) {
                uint32_t c = p->close[k];

                if (c == UINT32_MAX || c >= close)
                    return false;
                k = c;
                continue;
            }
            if (p->t[k].kind == TK_PUNCT && p->t[k].id == P_COMMA)
                return false;              /* a list, not a const expression */
        }
        j = close + 1;
    }
    return j < p->n && p_type_start(&p->t[j]);
}

const Node *p_arg_term(Parser *p) {
    uint8_t saved = p->allow_assign;
    const Node *e;

    /* A closure literal is an expression even though it starts with a
       parenthesised group and may be followed by `-> R` (SY-H6). */
    if (p_closure_ahead(p)) {
        p->allow_assign = 0;
        e = p_expr(p);
        p->allow_assign = saved;
        return e;
    }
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
