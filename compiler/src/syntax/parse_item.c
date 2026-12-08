#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

static bool generics_ahead(Parser *p) {
    return p_at(p, P_LPAREN) && p_peekn(p, 1)->kind == TK_IDENT &&
           p_peekn(p, 2)->kind == TK_PUNCT && p_peekn(p, 2)->id == P_COLON &&
           p_peekn(p, 3)->kind == TK_KW && p_peekn(p, 3)->id == KW_TYPE;
}

NodeList p_params(Parser *p) {
    NodeBuf out = { 0 };

    p_expect(p, P_LPAREN);
    if (!p_at(p, P_RPAREN))
        for (;;) {
            const Token *t = p_peek(p);
            Node *pa;

            if (t->kind != TK_IDENT)
                p_unexpected(p, "a parameter name");
            pa = p_node(p, NK_PARAM, t);
            pa->name = p_ident(p);
            p_expect(p, P_COLON);
            pa->a = p_type(p);
            p_buf_push(p, &out, p_end(p, pa));
            if (!p_accept(p, P_COMMA))
                break;
        }
    p_expect(p, P_RPAREN);
    return p_freeze(p, &out);
}

const Node *p_fn(Parser *p, bool pub) {
    const Token *t = p_expect_kw(p, KW_FN);
    Node *n = p_node(p, NK_FN, t);

    if (pub)
        n->flags |= NF_PUB;
    if (p_peek(p)->kind != TK_IDENT)
        p_unexpected(p, "a function name");
    n->name = p_ident(p);
    if (generics_ahead(p))
        n->a = p_generics(p);
    n->list = p_params(p);
    if (p_accept(p, P_ARROW))
        n->b = p_type(p);
    if (p_at(p, P_LBRACE))
        n->c = p_block(p);
    else
        p_expect(p, P_SEMI);
    return p_end(p, n);
}

static const Node *p_decl(Parser *p, NodeKind k, bool pub) {
    const Token *t = p_take(p);
    Node *n = p_node(p, k, t);

    if (pub)
        n->flags |= NF_PUB;
    if (p_peek(p)->kind != TK_IDENT)
        p_unexpected(p, "a name");
    n->name = p_ident(p);
    if (p_accept(p, P_COLON))
        n->a = p_type(p);
    if (p_accept(p, P_ASSIGN))
        n->b = p_expr(p);
    p_expect(p, P_SEMI);
    return p_end(p, n);
}

const Node *p_struct(Parser *p, bool pub) {
    const Token *t = p_expect_kw(p, KW_STRUCT);
    Node *n = p_node(p, NK_STRUCT, t);
    NodeBuf fields = { 0 };

    if (pub)
        n->flags |= NF_PUB;
    n->name = p_ident(p);
    if (generics_ahead(p))
        n->a = p_generics(p);
    if (p_accept(p, P_SEMI)) {
        n->flags |= NF_INTRINSIC;
        return p_end(p, n);
    }
    p_expect(p, P_LBRACE);
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
        const Token *ft = p_peek(p);
        Node *f = p_node(p, NK_FIELD, ft);

        f->name = p_ident(p);
        p_expect(p, P_COLON);
        f->a = p_type(p);
        p_buf_push(p, &fields, p_end(p, f));
        if (!p_accept(p, P_COMMA))
            break;
    }
    p_expect(p, P_RBRACE);
    n->list = p_freeze(p, &fields);
    return p_end(p, n);
}

const Node *p_item_body(Parser *p, bool pub) {
    if (p_at_kw(p, KW_FN))
        return p_fn(p, pub);
    if (p_at_kw(p, KW_STRUCT))
        return p_struct(p, pub);
    if (p_at_kw(p, KW_UNION))
        return p_union(p, pub);
    if (p_at_kw(p, KW_ENUM))
        return p_enum(p, pub);
    if (p_at_kw(p, KW_TYPE))
        return p_type_alias(p, pub);
    if (p_at_kw(p, KW_WHEN))
        return p_when(p, PC_ITEM);
    if (p_at_kw(p, KW_CONST))
        return p_decl(p, NK_CONST, pub);
    if (p_at_kw(p, KW_VAR))
        return p_decl(p, NK_VAR, pub);
    p_unexpected(p, "an item");
}

const Node *p_item(Parser *p) {
    bool pub = p_accept_kw(p, KW_PUB);

    return p_item_body(p, pub);
}

const Node *p_file(Parser *p) {
    const Token *t = p_peek(p);
    NodeBuf items = { 0 };
    Node *n;

    while (p_peek(p)->kind != TK_EOF)
        p_buf_push(p, &items, p_item(p));
    n = p_node(p, NK_FILE, t);
    n->list = p_freeze(p, &items);
    n->span.hi = p_prev(p)->hi;
    return n;
}

const Node *p_gparam(Parser *p) {
    const Token *t = p_peek(p);
    Node *n = p_node(p, NK_GPARAM, t);

    if (t->kind != TK_IDENT)
        p_unexpected(p, "a generic parameter");
    n->name = p_ident(p);
    p_expect(p, P_COLON);
    if (p_accept_kw(p, KW_TYPE))
        n->aux = GP_TYPE;
    else
        n->a = p_type(p);
    return p_end(p, n);
}

const Node *p_generics(Parser *p) {
    const Token *t = p_expect(p, P_LPAREN);
    NodeBuf gs = { 0 };
    Node *n;

    if (!p_at(p, P_RPAREN))
        for (;;) {
            p_buf_push(p, &gs, p_gparam(p));
            if (!p_accept(p, P_COMMA))
                break;
        }
    p_expect(p, P_RPAREN);
    n = p_node(p, NK_GENERICS, t);
    n->list = p_freeze(p, &gs);
    return p_end(p, n);
}

const Node *p_enum(Parser *p, bool pub) {
    const Token *t = p_expect_kw(p, KW_ENUM);
    Node *n = p_node(p, NK_ENUM, t);
    NodeBuf vs = { 0 };

    if (pub)
        n->flags |= NF_PUB;
    n->name = p_ident(p);
    if (generics_ahead(p))
        n->a = p_generics(p);
    if (p_accept(p, P_COLON))
        n->c = p_type(p);
    p_expect(p, P_LBRACE);
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
        const Token *vt = p_peek(p);
        Node *v = p_node(p, NK_VARIANT, vt);

        v->name = p_ident(p);
        if (p_accept(p, P_ASSIGN))
            v->a = p_expr(p);
        if (p_at(p, P_LPAREN)) {
            NodeBuf payload = { 0 };

            p_take(p);
            if (!p_at(p, P_RPAREN))
                for (;;) {
                    p_buf_push(p, &payload, p_type(p));
                    if (!p_accept(p, P_COMMA))
                        break;
                }
            p_expect(p, P_RPAREN);
            v->list = p_freeze(p, &payload);
        }
        p_buf_push(p, &vs, p_end(p, v));
        if (!p_accept(p, P_COMMA))
            break;
    }
    p_expect(p, P_RBRACE);
    n->list = p_freeze(p, &vs);
    return p_end(p, n);
}

const Node *p_union(Parser *p, bool pub) {
    const Token *t = p_expect_kw(p, KW_UNION);
    Node *n = p_node(p, NK_UNION, t);
    NodeBuf fields = { 0 };

    if (pub)
        n->flags |= NF_PUB;
    n->name = p_ident(p);
    if (generics_ahead(p))
        n->a = p_generics(p);
    p_expect(p, P_LBRACE);
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
        const Token *ft = p_peek(p);
        Node *f = p_node(p, NK_FIELD, ft);

        f->name = p_ident(p);
        p_expect(p, P_COLON);
        f->a = p_type(p);
        p_buf_push(p, &fields, p_end(p, f));
        if (!p_accept(p, P_COMMA))
            break;
    }
    p_expect(p, P_RBRACE);
    n->list = p_freeze(p, &fields);
    return p_end(p, n);
}

const Node *p_type_alias(Parser *p, bool pub) {
    const Token *t = p_expect_kw(p, KW_TYPE);
    Node *n = p_node(p, NK_TYPE_ALIAS, t);

    if (pub)
        n->flags |= NF_PUB;
    n->name = p_ident(p);
    if (generics_ahead(p))
        n->a = p_generics(p);
    p_expect(p, P_ASSIGN);
    n->b = p_type(p);
    p_expect(p, P_SEMI);
    return p_end(p, n);
}
