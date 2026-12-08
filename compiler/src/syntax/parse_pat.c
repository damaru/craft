#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

const Node *p_binder(Parser *p) {
    const Token *t = p_peek(p);
    Node *n;

    if (t->kind == TK_UNDERSCORE) {
        p_take(p);
        n = p_node(p, NK_PAT_WILD, t);
        n->span.hi = t->hi;
        return n;
    }
    if (t->kind == TK_IDENT) {
        p_take(p);
        n = p_node(p, NK_PAT_BIND, t);
        n->name = t->sym;
        n->span.hi = t->hi;
        return n;
    }
    if (t->kind == TK_PUNCT && t->id == P_LPAREN) {
        NodeBuf elems = { 0 };

        p_take(p);
        if (!p_at(p, P_RPAREN))
            for (;;) {
                p_buf_push(p, &elems, p_binder(p));
                if (!p_accept(p, P_COMMA))
                    break;
            }
        p_expect(p, P_RPAREN);
        n = p_node(p, NK_PAT_TUPLE, t);
        n->list = p_freeze(p, &elems);
        return p_end(p, n);
    }
    if (t->kind == TK_INT || t->kind == TK_CHAR || t->kind == TK_STRING ||
        t->kind == TK_KW) {
        const Node *lit = p_primary(p);
        Node *pat = p_node(p, NK_PAT_LIT, t);

        pat->a = lit;
        return p_end(p, pat);
    }
    p_unexpected(p, "a pattern");
}

const Node *p_pattern(Parser *p) {
    return p_binder(p);
}
