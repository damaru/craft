#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

static int binop_of(const Token *t) {
    if (t->kind == TK_KW)
        return t->id == KW_OR ? BIN_LOR : 0;
    if (t->kind != TK_PUNCT)
        return 0;
    switch ((Punct)t->id) {
    case P_OROR: return BIN_LOR;
    case P_ANDAND: return BIN_LAND;
    case P_PIPE: return BIN_BITOR;
    case P_CARET: return BIN_BITXOR;
    case P_AMP: return BIN_BITAND;
    case P_EQEQ: return BIN_EQ;
    case P_NE: return BIN_NE;
    case P_LT: return BIN_LT;
    case P_LE: return BIN_LE;
    case P_GT: return BIN_GT;
    case P_GE: return BIN_GE;
    case P_SHL: return BIN_SHL;
    case P_SHR: return BIN_SHR;
    case P_PLUS: return BIN_ADD;
    case P_MINUS: return BIN_SUB;
    case P_STAR: return BIN_MUL;
    case P_SLASH: return BIN_DIV;
    case P_PERCENT: return BIN_REM;
    default: return 0;
    }
}

static int prec_of(int op) {
    switch (op) {
    case BIN_LOR: return 1;
    case BIN_LAND: return 2;
    case BIN_BITOR: return 3;
    case BIN_BITXOR: return 4;
    case BIN_BITAND: return 5;
    case BIN_EQ:
    case BIN_NE: return 6;
    case BIN_LT:
    case BIN_LE:
    case BIN_GT:
    case BIN_GE: return 7;
    case BIN_SHL:
    case BIN_SHR: return 8;
    case BIN_ADD:
    case BIN_SUB: return 9;
    case BIN_MUL:
    case BIN_DIV:
    case BIN_REM: return 10;
    default: return 0;
    }
}

static const Node *binary(Parser *p, int min) {
    const Node *lhs = p_unary(p);

    for (;;) {
        const Token *t = p_peek(p);
        int op = binop_of(t);
        int prec;
        Node *n;

        if (t->kind == TK_KW && t->id == KW_OR && p_peekn(p, 1)->kind == TK_KW &&
            p_peekn(p, 1)->id == KW_ELSE) {
            Node *n;

            p_take(p);
            p_take(p);
            n = p_node(p, NK_OR_ELSE, t);
            n->a = lhs;
            if (p_accept(p, P_LPAREN)) {
                n->b = p_pattern(p);
                p_expect(p, P_RPAREN);
            }
            n->c = p_block(p);
            lhs = p_end(p, n);
            continue;
        }
        if (!op)
            break;
        prec = prec_of(op);
        if (prec < min)
            break;
        if (lhs->kind == NK_BINARY && !(lhs->flags & NF_PAREN)) {
            int prev = lhs->aux;

            if ((prec == 7 || prec == 6) &&
                (prev == BIN_LT || prev == BIN_LE || prev == BIN_GT || prev == BIN_GE ||
                 prev == BIN_EQ || prev == BIN_NE))
                p_fail(p, E_106, t, "comparison operators do not chain");
            if (op == BIN_LOR && prev == BIN_LOR && t->kind == TK_KW &&
                (lhs->flags & NF_SUGAR))
                p_fail(p, E_106, t, "'or' does not chain");
            if ((op == BIN_BITAND || op == BIN_BITOR || op == BIN_BITXOR) &&
                (prev == BIN_BITAND || prev == BIN_BITOR || prev == BIN_BITXOR) && prev != op)
                p_fail(p, E_108, t, "mixed bitwise operators need parentheses");
        }
        p_take(p);
        n = p_node(p, NK_BINARY, t);
        n->aux = (uint16_t)op;
        n->a = lhs;
        if (t->kind == TK_KW && t->id == KW_OR)
            n->flags |= NF_SUGAR;
        n->b = binary(p, prec + 1);
        if ((op == BIN_BITAND || op == BIN_BITOR || op == BIN_BITXOR) &&
            n->b && n->b->kind == NK_BINARY && !(n->b->flags & NF_PAREN) &&
            n->b->a && n->b->a->kind != NK_BINARY &&
            (n->b->aux == BIN_BITAND || n->b->aux == BIN_BITOR || n->b->aux == BIN_BITXOR) &&
            n->b->aux != op)
            p_fail(p, E_108, t, "mixed bitwise operators need parentheses");
        lhs = p_end(p, n);
    }
    return lhs;
}

const Node *p_expr(Parser *p) {
    uint8_t saved = p->nostruct;
    const Node *e;

    p->nostruct = 0;
    e = binary(p, 1);
    p->nostruct = saved;
    return e;
}

const Node *p_cond_expr(Parser *p) {
    uint8_t saved = p->nostruct;
    uint8_t assigns = p->allow_assign;

    p->nostruct = 1;
    p->allow_assign = 0;
    {
        const Node *e = binary(p, 1);

        p->nostruct = saved;
        p->allow_assign = assigns;
        return e;
    }
}

const Node *p_lor_level(Parser *p) {
    return p_cond_expr(p);
}
