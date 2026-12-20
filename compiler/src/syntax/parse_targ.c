#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

static bool operator_next(const Token *t) {
    if (t->kind != TK_PUNCT)
        return false;
    switch ((Punct)t->id) {
    case P_PLUS: case P_MINUS: case P_STAR: case P_SLASH: case P_PERCENT:
    case P_SHL: case P_SHR: case P_AMP: case P_PIPE: case P_CARET:
    case P_EQEQ: case P_NE: case P_LT: case P_LE: case P_GT: case P_GE:
    case P_DOTDOT: case P_DOTDOTEQ:
        return true;
    default:
        return false;
    }
}

static const Node *dyn_bound(Parser *p) {
    const Token *t = p_peek(p);
    Node *n = p_node(p, NK_DYN_BOUND, t);
    NodeBuf bounds = { 0 };

    for (;;) {
        const Token *b = p_peek(p);
        const Node *item = b->kind == TK_KW && b->id == KW_STATIC ? p_type(p) : p_path(p);

        p_buf_push(p, &bounds, item);
        if (!p_accept(p, P_PLUS))
            break;
        if (p_peek(p)->kind != TK_IDENT && !(p_peek(p)->kind == TK_KW && p_peek(p)->id == KW_STATIC))
            break;
    }
    n->list = p_freeze(p, &bounds);
    return p_end(p, n);
}

const Node *p_type_arg(Parser *p) {
    if (p_peek(p)->kind == TK_IDENT && p_peekn(p, 1)->kind == TK_PUNCT && p_peekn(p, 1)->id == P_PLUS)
        return dyn_bound(p);
    if (p_peek(p)->kind == TK_IDENT && operator_next(p_peekn(p, 1)))
        return p_expr(p);
    if (p_peek(p)->kind == TK_IDENT &&
        p_peekn(p, 1)->kind == TK_PUNCT && p_peekn(p, 1)->id == P_DOT &&
        p_peekn(p, 2)->kind == TK_IDENT && operator_next(p_peekn(p, 3)))
        return p_expr(p);
    if (p_type_start(p_peek(p)))
        return p_type(p);

    return p_expr(p);
}

NodeList p_type_args(Parser *p) {
    NodeBuf args = { 0 };

    p_expect(p, P_LPAREN);
    if (!p_at(p, P_RPAREN))
        for (;;) {
            p_buf_push(p, &args, p_type_arg(p));
            if (!p_accept(p, P_COMMA))
                break;
        }
    p_expect(p, P_RPAREN);
    return p_freeze(p, &args);
}
