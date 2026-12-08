#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

const Node *p_stmt(Parser *p) {
    const Token *t = p_peek(p);

    p_enter(p);
    if (t->kind == TK_KW && (t->id == KW_CONST || t->id == KW_VAR)) {
        Node *n;

        p_take(p);
        n = p_node(p, NK_LET, t);
        n->aux = t->id == KW_CONST ? LET_CONST : LET_VAR;
        n->a = p_binder(p);
        if (p_accept(p, P_COLON))
            n->b = p_type(p);
        if (p_accept(p, P_ASSIGN))
            n->c = p_expr(p);
        p_expect(p, P_SEMI);
        p_leave(p);
        return p_end(p, n);
    }
    if (t->kind == TK_KW && t->id == KW_RETURN) {
        Node *n;

        p_take(p);
        n = p_node(p, NK_RETURN, t);
        if (!p_at(p, P_SEMI))
            n->a = p_expr(p);
        p_expect(p, P_SEMI);
        p_leave(p);
        return p_end(p, n);
    }
    if (t->kind == TK_KW && t->id == KW_BREAK) {
        Node *n;

        p_take(p);
        n = p_node(p, NK_BREAK, t);
        if (p_peek(p)->kind == TK_IDENT)
            n->name = p_take(p)->sym;
        p_expect(p, P_SEMI);
        p_leave(p);
        return p_end(p, n);
    }
    if (t->kind == TK_KW && t->id == KW_CONTINUE) {
        Node *n;

        p_take(p);
        n = p_node(p, NK_CONTINUE, t);
        if (p_peek(p)->kind == TK_IDENT)
            n->name = p_take(p)->sym;
        p_expect(p, P_SEMI);
        p_leave(p);
        return p_end(p, n);
    }
    if (t->kind == TK_PUNCT && t->id == P_LBRACE) {
        const Node *b = p_block(p);

        p_leave(p);
        return b;
    }
    {
        const Node *e = p_expr(p);
        Node *n;

        if (p_accept(p, P_ASSIGN)) {
            n = p_node(p, NK_ASSIGN, t);
            n->aux = AS_SET;
            n->a = e;
            n->b = p_expr(p);
            p_expect(p, P_SEMI);
            p_leave(p);
            return p_end(p, n);
        }
        p_expect(p, P_SEMI);
        n = p_node(p, NK_EXPR_STMT, t);
        n->a = e;
        p_leave(p);
        return p_end(p, n);
    }
}
