#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

static int assign_aux(const Token *t) {
    if (t->kind != TK_PUNCT)
        return 0;
    switch ((Punct)t->id) {
    case P_ASSIGN: return AS_SET;
    case P_PLUSEQ: return AS_ADD;
    case P_MINUSEQ: return AS_SUB;
    case P_STAREQ: return AS_MUL;
    case P_SLASHEQ: return AS_DIV;
    case P_PERCENTEQ: return AS_REM;
    case P_AMPEQ: return AS_AND;
    case P_PIPEEQ: return AS_OR;
    case P_CARETEQ: return AS_XOR;
    case P_SHLEQ: return AS_SHL;
    case P_SHREQ: return AS_SHR;
    default: return 0;
    }
}

const Node *p_stmt(Parser *p) {
    const Token *t = p_peek(p);

    p_enter(p);
    if (t->kind == TK_PUNCT && t->id == P_SEMI) {
        p_take(p);
        p_leave(p);
        return NULL;
    }
    p_check_foreign_word(p, t);
    if (t->kind == TK_KW && t->id == KW_TEST) {
        const Token *save = t;

        p_take(p);
        while (p_peek(p)->kind != TK_EOF) {
            if (p_at(p, P_LBRACE)) {
                uint32_t close = p->close ? p->close[p->i] : UINT32_MAX;

                p->i = close == UINT32_MAX ? p->n - 1 : close + 1;
                break;
            }
            if (p_at(p, P_SEMI)) {
                p_take(p);
                break;
            }
            p_take(p);
        }
        p_fail(p, E_113, save, "'test' items are only allowed at item level");
    }
    if (t->kind == TK_KW && (t->id == KW_FN || t->id == KW_STRUCT || t->id == KW_UNION ||
                             t->id == KW_ENUM || t->id == KW_TYPE ||
                             t->id == KW_EXTERN || t->id == KW_PUB)) {
        const Node *it = p_item(p);

        p_leave(p);
        return it;
    }
    if (t->kind == TK_KW && (t->id == KW_CONST || t->id == KW_VAR)) {
        Node *n;

        p_take(p);
        if (p_peek(p)->kind == TK_KW) {
            const Token *save = p_peek(p);

            while (!p_at(p, P_SEMI) && !p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF)
                p_take(p);
            p_accept(p, P_SEMI);
            p_fail(p, E_113, save, "'%s' is a reserved word", kw_name((Kw)save->id));
        }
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
    if (t->kind == TK_IDENT && t->sym == ast_words(p->ast)->select &&
        p_peekn(p, 1)->kind == TK_PUNCT && p_peekn(p, 1)->id == P_LBRACE) {
        const Node *sel = p_select(p);

        p_leave(p);
        return sel;
    }
    if (t->kind == TK_KW && t->id == KW_MATCH) {
        const Node *n = p_match(p);

        p_leave(p);
        return n;
    }
    if (t->kind == TK_KW && t->id == KW_IF) {
        const Node *n = p_if(p);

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
        if (p_accept(p, P_LPAREN)) {
            /* `defer (e) { ... }` runs on the Err path; the flag is what the
               kind table documents (NF_ERR_DEFER) and nothing set it. */
            n->name = p_ident(p);
            n->flags |= NF_ERR_DEFER;
            p_expect(p, P_RPAREN);
        }
        n->a = p_block(p);
        p_leave(p);
        return p_end(p, n);
    }
    if (t->kind == TK_KW && t->id == KW_ASM) {
        const Token *at = p_take(p);
        Node *n = p_node(p, NK_ASM, at);
        NodeBuf ops = { 0 };

        p_expect(p, P_LPAREN);
        if (!p_at(p, P_RPAREN))
            for (;;) {
                p_buf_push(p, &ops, p_expr(p));
                if (!p_accept(p, P_COMMA) || p_at(p, P_RPAREN))
                    break;
            }
        p_expect(p, P_RPAREN);
        p_expect(p, P_SEMI);
        n->list = p_freeze(p, &ops);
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
        const Node *e;
        Node *n;

        p->allow_assign = 1;
        e = p_expr(p);
        p->allow_assign = 0;

        {
            int aop = assign_aux(p_peek(p));

            if (aop) {
                p_take(p);
                n = p_node(p, NK_ASSIGN, t);
                n->aux = (uint16_t)aop;
                n->a = e;
                n->b = p_expr(p);
                if (!p_at(p, P_RPAREN) && !p_at(p, P_RBRACE))
                    p_expect(p, P_SEMI);
                p_leave(p);
                return p_end(p, n);
            }
        }
        {
            bool tail = false;

            if (!p_accept(p, P_SEMI)) {
                bool blockish = e->kind == NK_SCOPE || e->kind == NK_UNSAFE ||
                                e->kind == NK_BLOCK || e->kind == NK_IF ||
                                e->kind == NK_MATCH;

                if (!blockish && !p_at(p, P_RBRACE) && !p_at(p, P_RPAREN))
                    p_expect(p, P_SEMI);
                else if (!blockish)
                    tail = true;
            }
            n = p_node(p, NK_EXPR_STMT, t);
            n->a = e;
            if (tail)
                n->flags |= NF_TAIL;
        }
        p_leave(p);
        return p_end(p, n);
    }
}
