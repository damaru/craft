#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

const Node *p_if(Parser *p) {
    const Token *t = p_expect_kw(p, KW_IF);
    Node *n = p_node(p, NK_IF, t);

    n->a = p_cond_expr(p);
    n->b = p_block(p);
    if (p_accept_kw(p, KW_ELSE)) {
        if (p_at_kw(p, KW_IF))
            n->c = p_if(p);
        else if (p_at(p, P_LBRACE))
            n->c = p_block(p);
        else
            p_unexpected(p, "'if' or a block after 'else'");
    }
    return p_end(p, n);
}

const Node *p_arm(Parser *p) {
    const Token *t = p_peek(p);
    Node *n = p_node(p, NK_ARM, t);

    if (p_peek(p)->kind == TK_UNDERSCORE) {
        p_take(p);
        n->flags |= NF_DEFAULT;
    } else if (p_accept_kw(p, KW_DEFAULT)) {
        n->flags |= NF_DEFAULT;
        if (p_at_kw(p, KW_IF)) {
            const Token *save = p_peek(p);

            while (p_peek(p)->kind != TK_EOF) {
                if (p_at(p, P_LBRACE)) {
                    uint32_t close = p->close ? p->close[p->i] : UINT32_MAX;

                    p->i = close == UINT32_MAX ? p->n - 1 : close + 1;
                    break;
                }
                if (p_at(p, P_FATARROW)) {
                    p_take(p);
                    continue;
                }
                p_take(p);
            }
            p_fail(p, E_114, save, "a default arm cannot have a guard");
        }
    } else {
        n->a = p_pattern(p);
    }
    if (p_at_kw(p, KW_IF)) {
        uint8_t saved = p->guard;

        p_take(p);
        p->guard = 1;
        n->b = p_cond_expr(p);
        p->guard = saved;
    }
    p_expect(p, P_FATARROW);
    if (p_at(p, P_LBRACE)) {
        n->c = p_block(p);
    } else {
        n->c = p_expr(p);
        n->flags |= NF_EXPR_ARM;
        if (!p_accept(p, P_COMMA) && !p_at(p, P_RBRACE))
            p_unexpected(p, "',' or '}' after an expression arm");
    }
    p_accept(p, P_COMMA);
    return p_end(p, n);
}

const Node *p_match(Parser *p) {
    const Token *t = p_expect_kw(p, KW_MATCH);
    Node *n = p_node(p, NK_MATCH, t);
    NodeBuf arms = { 0 };

    n->a = p_cond_expr(p);
    p_expect(p, P_LBRACE);
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
        if (p->splices && p_peek(p)->kind == TK_SPLICE &&
            !(p_peekn(p, 1)->kind == TK_PUNCT &&
              (p_peekn(p, 1)->id == P_FATARROW || p_peekn(p, 1)->id == P_PIPE)) &&
            !(p_peekn(p, 1)->kind == TK_KW && p_peekn(p, 1)->id == KW_IF))
            p_buf_push(p, &arms, p_splice(p));
        else
            p_buf_push(p, &arms, p_arm(p));
    }
    p_expect(p, P_RBRACE);
    n->list = p_freeze(p, &arms);
    return p_end(p, n);
}
