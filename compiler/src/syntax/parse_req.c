#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

static const Node *law_member(Parser *p, NodeKind k, NodeBuf *out, bool in_req) {
    const Token *t = p_peek(p);
    Node *n;
    NodeBuf params = { 0 };

    p_take(p);
    n = p_node(p, k, t);
    if (p_peek(p)->kind != TK_IDENT)
        p_unexpected(p, "a law name");
    n->name = p_ident(p);
    if (!p_accept(p, P_LPAREN))
        goto tail;
    if (!p_at(p, P_RPAREN))
        for (;;) {
            const Token *pt = p_peek(p);
            Node *pa = p_node(p, NK_PARAM, pt);

            pa->name = p_ident(p);
            if (p_accept(p, P_COLON))
                pa->a = p_type(p);
            p_buf_push(p, &params, p_end(p, pa));
            if (!p_accept(p, P_COMMA))
                break;
        }
    p_expect(p, P_RPAREN);
    n->list = p_freeze(p, &params);
    if (p_accept(p, P_ARROW))
        n->a = p_cond_expr(p);
tail:
    if ((k == NK_LAW || k == NK_SAT_LAW) && p_at_word(p, ast_words(p->ast)->by)) {
        p_take(p);
        n->b = p_discharge(p);
    } else if ((k == NK_LAW || k == NK_SAT_LAW) && n->a && !in_req) {
        p_fail(p, E_114, p_peek(p), "a law with a proposition needs 'by'");
    }
    p_expect(p, P_SEMI);
    p_buf_push(p, out, p_end(p, n));
    return n;
}

const Node *p_law(Parser *p, bool pub, bool in_req) {
    NodeBuf out = { 0 };
    const Node *n;

    n = law_member(p, NK_LAW, &out, in_req);
    if (pub)
        ((Node *)n)->flags |= NF_PUB;
    return n;
}

const Node *p_requirement(Parser *p, bool pub) {
    const Token *t = p_take(p);
    Node *n = p_node(p, NK_REQUIREMENT, t);
    NodeBuf members = { 0 };
    const Words *w = ast_words(p->ast);

    if (pub)
        n->flags |= NF_PUB;
    n->name = p_ident(p);
    if (p_at(p, P_LPAREN))
        n->a = p_req_generics(p);
    n->b = p_where(p);
    p_expect(p, P_LBRACE);
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
        if (p_at_kw(p, KW_FN)) {
            const Node *fn;

            p->in_req++;
            fn = p_fn(p, false, false);
            p->in_req--;
            ((Node *)fn)->flags |= NF_REQ_OP;
            p_buf_push(p, &members, fn);
        } else if (p_at_word(p, w->law) || p_at_word(p, w->theorem)) {
            const Node *law = p_law(p, false, true);

            p_buf_push(p, &members, law);
        } else {
            p_unexpected(p, "a requirement member");
        }
    }
    p_expect(p, P_RBRACE);
    n->list = p_freeze(p, &members);
    return p_end(p, n);
}

const Node *p_satisfy(Parser *p) {
    const Token *t = p_peek(p);
    Node *n = p_node(p, NK_SATISFY, t);
    const Words *w = ast_words(p->ast);
    NodeBuf args = { 0 };
    NodeBuf members = { 0 };

    if (p_accept_kw(p, KW_UNSAFE))
        n->flags |= NF_UNSAFE;
    p_take(p);
    if (p_at(p, P_LPAREN))
        n->a = p_generics(p);
    n->c = p_path(p);
    p_expect(p, P_LPAREN);
    if (!p_at(p, P_RPAREN))
        for (;;) {
            p_buf_push(p, &args, p_type(p));
            if (!p_accept(p, P_COMMA))
                break;
        }
    p_expect(p, P_RPAREN);
    n->list = p_freeze(p, &args);
    n->b = p_where(p);
    p_expect(p, P_LBRACE);
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
        const Token *mt = p_peek(p);
        Node *m;

        if (p_at_kw(p, KW_CONST)) {
            p_take(p);
            m = p_node(p, NK_CONST, mt);
            m->name = p_ident(p);
            p_expect(p, P_ASSIGN);
            m->b = p_expr(p);
            p_expect(p, P_SEMI);
            p_buf_push(p, &members, p_end(p, m));
        } else if (p_at_word(p, w->law) || p_at_word(p, w->theorem)) {
            law_member(p, NK_SAT_LAW, &members, false);
        } else if (p_at_word(p, w->requires) || p_at_word(p, w->ensures)) {
            int aux = p_at_word(p, w->requires) ? CT_REQUIRES : CT_ENSURES;

            p_take(p);
            m = p_node(p, NK_SAT_CONTRACT, mt);
            m->aux = (uint16_t)aux;
            if (!p_at_word(p, w->by))
                p_unexpected(p, "by");
            p_take(p);
            m->a = p_discharge(p);
            p_expect(p, P_SEMI);
            p_buf_push(p, &members, p_end(p, m));
        } else {
            p_unexpected(p, "a satisfaction member");
        }
    }
    p_expect(p, P_RBRACE);
    n->list2 = p_freeze(p, &members);
    return p_end(p, n);
}

bool p_satisfy_ahead(Parser *p, uint32_t k) {
    return p_peekn(p, k)->kind == TK_IDENT &&
           p_peekn(p, k)->sym == ast_words(p->ast)->satisfy;
}
