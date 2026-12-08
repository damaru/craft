#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

const Node *p_stmt(Parser *p) {
    const Token *t = p_peek(p);

    p_enter(p);
    p_check_foreign_word(p, t);
    if (t->kind == TK_KW && (t->id == KW_FN || t->id == KW_STRUCT || t->id == KW_UNION ||
                             t->id == KW_ENUM || t->id == KW_TYPE || t->id == KW_TEST ||
                             t->id == KW_EXTERN || t->id == KW_PUB)) {
        const Node *it = p_item(p);

        p_leave(p);
        return it;
    }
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
    if (t->kind == TK_KW && t->id == KW_IF) {
        const Node *n = p_if(p);

        p_leave(p);
        return n;
    }
    if (t->kind == TK_KW && t->id == KW_MATCH) {
        const Node *n = p_match(p);

        p_leave(p);
        return n;
    }
    if (t->kind == TK_KW && t->id == KW_WHILE) {
        const Node *n = p_while(p);

        p_leave(p);
        return n;
    }
    if (t->kind == TK_KW && t->id == KW_FOR) {
        const Node *n = p_for(p);

        p_leave(p);
        return n;
    }
    if (t->kind == TK_KW && t->id == KW_WHEN) {
        const Node *n = p_when(p, PC_STMT);

        p_leave(p);
        return n;
    }
    if (t->kind == TK_KW && t->id == KW_DEFER) {
        Node *n;

        p_take(p);
        n = p_node(p, NK_DEFER, t);
        n->a = p_block(p);
        p_leave(p);
        return p_end(p, n);
    }
    if (t->kind == TK_KW && t->id == KW_GOTO) {
        Node *n;

        p_take(p);
        n = p_node(p, NK_GOTO, t);
        if (p_peek(p)->kind == TK_IDENT)
            n->name = p_take(p)->sym;
        p_expect(p, P_SEMI);
        p_leave(p);
        return p_end(p, n);
    }
    if (t->kind == TK_IDENT && p_peekn(p, 1)->kind == TK_PUNCT &&
        p_peekn(p, 1)->id == P_COLON) {
        Node *n;

        p_take(p);
        p_take(p);
        n = p_node(p, NK_LABEL, t);
        n->name = t->sym;
        n->a = p_stmt(p);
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
