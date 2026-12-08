#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

static const Node *lit_node(Parser *p, NodeKind k) {
    const Token *t = p_take(p);
    Node *n = p_node(p, k, t);

    switch (k) {
    case NK_INT:
    case NK_FLOAT:
        n->name = t->sym;
        n->val = t->val;
        break;
    case NK_STRING:
        n->name = t->sym;
        if (t->flags & TF_RAW)
            n->flags |= NF_RAW;
        break;
    case NK_CHAR:
    case NK_DURATION:
        n->val = t->val;
        break;
    default:
        break;
    }
    n->span.hi = t->hi;
    return n;
}

const Node *p_primary(Parser *p) {
    const Token *t = p_peek(p);

    p_enter(p);
    switch (t->kind) {
    case TK_INT:
        p_leave(p);
        return lit_node(p, NK_INT);
    case TK_FLOAT:
        p_leave(p);
        return lit_node(p, NK_FLOAT);
    case TK_STRING:
        p_leave(p);
        return lit_node(p, NK_STRING);
    case TK_CHAR:
        p_leave(p);
        return lit_node(p, NK_CHAR);
    case TK_DURATION:
        p_leave(p);
        return lit_node(p, NK_DURATION);
    case TK_SPLICE: {
        Node *n;

        p_take(p);
        if (!p->splices)
            p_fail(p, E_103, t, "'$' splice outside a quote");
        n = p_node(p, NK_SPLICE, t);
        n->name = t->sym;
        n->span.hi = t->hi;
        p_leave(p);
        return n;
    }
    case TK_IDENT: {
        Node *n;

        p_take(p);
        n = p_node(p, NK_IDENT, t);
        n->name = t->sym;
        n->span.hi = t->hi;
        p_leave(p);
        return n;
    }
    case TK_UNDERSCORE:
        p_take(p);
        p_fail(p, E_114, t, "'_' is not an expression");
    case TK_KW:
        switch ((Kw)t->id) {
        case KW_TRUE: {
            Node *n;

            p_take(p);
            n = p_node(p, NK_BOOL, t);
            n->val = 1;
            n->span.hi = t->hi;
            p_leave(p);
            return n;
        }
        case KW_FALSE: {
            Node *n;

            p_take(p);
            n = p_node(p, NK_BOOL, t);
            n->val = 0;
            n->span.hi = t->hi;
            p_leave(p);
            return n;
        }
        case KW_NULL: {
            Node *n;

            p_take(p);
            n = p_node(p, NK_NULL, t);
            n->span.hi = t->hi;
            p_leave(p);
            return n;
        }
        case KW_IF: {
            const Node *e = p_if(p);

            p_leave(p);
            return e;
        }
        case KW_MATCH: {
            const Node *e = p_match(p);

            p_leave(p);
            return e;
        }
        case KW_QUOTE: {
            const Node *e = p_quote(p);

            p_leave(p);
            return e;
        }
        case KW_SIZEOF:
        case KW_ALIGNOF: {
            Node *n;

            p_take(p);
            n = p_node(p, t->id == KW_SIZEOF ? NK_SIZEOF : NK_ALIGNOF, t);
            p_expect(p, P_LPAREN);
            n->a = p_type(p);
            p_expect(p, P_RPAREN);
            p_leave(p);
            return p_end(p, n);
        }
        default:
            break;
        }
        break;
    case TK_PUNCT:
        if (t->id == P_LPAREN) {
            NodeBuf elems = { 0 };
            Node *n;

            p_take(p);
            if (!p_at(p, P_RPAREN))
                for (;;) {
                    p_buf_push(p, &elems, p_expr(p));
                    if (!p_accept(p, P_COMMA))
                        break;
                }
            p_expect(p, P_RPAREN);
            if (elems.n == 1) {
                Node *e = (Node *)elems.v[0];

                e->flags |= NF_PAREN;
                p_leave(p);
                return e;
            }
            n = p_node(p, NK_TUPLE, t);
            n->list = p_freeze(p, &elems);
            p_leave(p);
            return p_end(p, n);
        }
        if (t->id == P_LBRACK) {
            NodeBuf elems = { 0 };
            Node *n;

            p_take(p);
            while (!p_at(p, P_RBRACK) && p_peek(p)->kind != TK_EOF) {
                p_buf_push(p, &elems, p_expr(p));
                if (!p_accept(p, P_COMMA))
                    break;
            }
            n = p_node(p, NK_ARRAY_LIT, t);
            if (p_accept(p, P_DOTDOT))
                n->flags |= NF_ZERO_FILL;
            p_expect(p, P_RBRACK);
            n->list = p_freeze(p, &elems);
            p_leave(p);
            return p_end(p, n);
        }
        break;
    default:
        break;
    }
    p_unexpected(p, "an expression");
}
