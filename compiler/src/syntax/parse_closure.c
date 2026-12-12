#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

bool p_closure_ahead(Parser *p) {
    uint32_t close;

    if (!p_at(p, P_LPAREN) || !p->close || p->guard)
        return false;
    close = p->close[p->i];
    if (close == UINT32_MAX || close + 1 >= p->n)
        return false;
    {
        const Token *t = &p->t[close + 1];

        return (t->kind == TK_KW && t->id == KW_USE) ||
               (t->kind == TK_PUNCT && (t->id == P_ARROW || t->id == P_FATARROW));
    }
}

static NodeList closure_params(Parser *p) {
    NodeBuf out = { 0 };

    p_expect(p, P_LPAREN);
    if (!p_at(p, P_RPAREN))
        for (;;) {
            const Token *t = p_peek(p);
            Node *pa;

            pa = p_node(p, NK_PARAM, t);
            if (p_accept_kw(p, KW_VAR))
                pa->flags |= NF_VAR;
            /* `($name) => ...` inside a quote: the binder arrives through a
               splice (Q152), so the name is the splice's own node, kept in
               `e` for ast_splice_subst to resolve and for the HIR builder to
               see that the binder has the caller's hygiene. */
            if (p_peek(p)->kind == TK_SPLICE) {
                pa->e = p_splice(p);
                pa->name = pa->e->name;
            } else {
                if (p_peek(p)->kind != TK_IDENT)
                    p_unexpected(p, "a closure parameter");
                pa->name = p_ident(p);
            }
            if (p_accept(p, P_COLON))
                pa->a = p_type(p);
            p_buf_push(p, &out, p_end(p, pa));
            if (!p_accept(p, P_COMMA) || p_at(p, P_RPAREN))
                break;
        }
    p_expect(p, P_RPAREN);
    return p_freeze(p, &out);
}

static NodeList captures(Parser *p) {
    NodeBuf out = { 0 };

    p_expect_kw(p, KW_USE);
    p_expect(p, P_LBRACK);
    if (!p_at(p, P_RBRACK))
        for (;;) {
            const Token *t = p_peek(p);
            Node *c;
            int kind = CAP_MOVE;

            if (p_accept(p, P_AMP))
                kind = CAP_REF;
            else if (p_accept(p, P_CARET))
                kind = CAP_MUT;
            if (p_peek(p)->kind != TK_IDENT)
                p_unexpected(p, "a capture");
            c = p_node(p, NK_CAPTURE, t);
            c->aux = (uint16_t)kind;
            c->name = p_ident(p);
            p_buf_push(p, &out, p_end(p, c));
            if (!p_accept(p, P_COMMA))
                break;
        }
    p_expect(p, P_RBRACK);
    return p_freeze(p, &out);
}

const Node *p_closure_at(Parser *p) {
    const Token *t = p_peek(p);
    Node *n = p_node(p, NK_CLOSURE, t);

    n->list = closure_params(p);
    if (p_at_kw(p, KW_USE)) {
        n->list2 = captures(p);
        n->flags |= NF_HAS_CAPTURES;
    }
    if (p_accept(p, P_ARROW))
        n->a = p_type(p);
    p_expect(p, P_FATARROW);
    n->b = p_at(p, P_LBRACE) ? p_block(p) : p_expr(p);
    return p_end(p, n);
}

const Node *p_paren(Parser *p) {
    const Token *t = p_peek(p);
    NodeBuf elems = { 0 };
    Node *n;

    if (p_closure_ahead(p))
        return p_closure_at(p);
    bool trailing = false;

    p_expect(p, P_LPAREN);
    if (!p_at(p, P_RPAREN))
        for (;;) {
            uint8_t saved = p->allow_assign;
            const Node *el;

            p->allow_assign = 0;
            el = p_expr(p);
            p->allow_assign = saved;
            p_buf_push(p, &elems, el);
            if (!p_accept(p, P_COMMA)) {
                trailing = false;
                break;
            }
            trailing = true;
            if (p_at(p, P_RPAREN))
                break;
        }
    p_expect(p, P_RPAREN);
    if (elems.n == 1 && trailing)
        p_fail(p, E_111, t, "a tuple needs two or more elements");
    if (elems.n == 1) {
        Node *e = (Node *)elems.v[0];

        e->flags |= NF_PAREN;
        return e;
    }
    n = p_node(p, NK_TUPLE, t);
    n->list = p_freeze(p, &elems);
    return p_end(p, n);
}
