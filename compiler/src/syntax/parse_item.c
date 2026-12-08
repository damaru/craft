#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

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
