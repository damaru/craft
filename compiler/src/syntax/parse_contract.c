#include "parser_state.h"

#include <string.h>

#include "ast_priv.h"
#include "codes.h"

static const Node *p_domain(Parser *p) {
    const Token *t = p_peek(p);
    Node *n = p_node(p, NK_DOMAIN, t);

    if (p_at_word(p, ast_words(p->ast)->all)) {
        p_take(p);
        n->aux = DOM_ALL;
        p_expect(p, P_LPAREN);
        p_expect(p, P_RPAREN);
    } else if (p_at_word(p, ast_words(p->ast)->sample)) {
        p_take(p);
        n->aux = DOM_SAMPLE;
        p_expect(p, P_LPAREN);
        n->a = p_expr(p);
        p_expect(p, P_RPAREN);
    } else {
        n->aux = DOM_RANGE;
        n->a = p_cond_expr(p);
        if (p_accept(p, P_DOTDOTEQ))
            n->flags |= NF_INCL;
        else
            p_expect(p, P_DOTDOT);
        n->b = p_cond_expr(p);
    }
    return p_end(p, n);
}

const Node *p_discharge(Parser *p) {
    const Token *t = p_peek(p);
    Node *n = p_node(p, NK_DISCHARGE, t);
    Words *w = (Words *)ast_words(p->ast);

    if (p_at_word(p, w->proof)) {
        p_take(p);
        n->aux = DIS_PROOF;
        if (p_accept(p, P_LPAREN)) {
            const Token *id = p_peek(p);
            Node *e = p_node(p, NK_IDENT, id);

            e->name = p_ident(p);
            e->span.hi = id->hi;
            n->a = e;
            p_expect(p, P_RPAREN);
        }
    } else if (p_at_word(p, w->check)) {
        p_take(p);
        n->aux = DIS_CHECK;
        p_expect(p, P_LPAREN);
        {
            const Token *id = p_peek(p);
            Node *e = p_node(p, NK_IDENT, id);

            e->name = p_ident(p);
            e->span.hi = id->hi;
            n->a = e;
        }
        p_expect(p, P_RPAREN);
    } else if (p_at_word(p, w->assume)) {
        p_take(p);
        n->aux = DIS_ASSUME;
        p_expect(p, P_LPAREN);
        {
            const Token *s = p_peek(p);
            Node *e = p_node(p, NK_STRING, s);

            e->name = p_take(p)->sym;
            e->span.hi = s->hi;
            n->a = e;
        }
        p_expect(p, P_RPAREN);
    } else if (p_at_kw(p, KW_TEST)) {
        p_take(p);
        n->aux = DIS_TEST;
        p_expect(p, P_LPAREN);
        n->a = p_domain(p);
        p_expect(p, P_RPAREN);
    } else if (t->kind == TK_IDENT && strcmp(node_text(p->ast, t->sym), "runtime") == 0) {
        p_take(p);
        n->aux = DIS_RUNTIME;
    } else if (t->kind == TK_IDENT && strcmp(node_text(p->ast, t->sym), "axiom") == 0) {
        p_take(p);
        n->aux = DIS_AXIOM;
        p_expect(p, P_LPAREN);
        {
            const Token *s = p_peek(p);
            Node *e = p_node(p, NK_STRING, s);

            e->name = p_take(p)->sym;
            e->span.hi = s->hi;
            n->a = e;
        }
        p_expect(p, P_RPAREN);
    } else {
        p_unexpected(p, "a discharge");
    }
    return p_end(p, n);
}

void p_contracts(Parser *p, NodeBuf *out) {
    Words *w = (Words *)ast_words(p->ast);

    for (;;) {
        const Token *t = p_peek(p);
        Node *c;

        if (p_at_word(p, w->requires)) {
            p_take(p);
            c = p_node(p, NK_CONTRACT, t);
            c->aux = CT_REQUIRES;
            p_expect(p, P_LPAREN);
            c->a = p_expr(p);
            p_expect(p, P_RPAREN);
        } else if (p_at_word(p, w->ensures)) {
            p_take(p);
            c = p_node(p, NK_CONTRACT, t);
            c->aux = CT_ENSURES;
            p_expect(p, P_LPAREN);
            c->a = p_closure_at(p);
            p_expect(p, P_RPAREN);
        } else if (p_at_word(p, w->by)) {
            p_take(p);
            c = p_node(p, NK_CONTRACT, t);
            c->aux = CT_BY;
            c->a = p_discharge(p);
        } else {
            break;
        }
        p_buf_push(p, out, p_end(p, c));
    }
}
