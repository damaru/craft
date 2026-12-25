#include "parser_state.h"

#include <stdio.h>
#include <string.h>

#include "ast_priv.h"
#include "codes.h"

/* Look ahead past `provide (...)` to see if `{` immediately follows `)`. */
static bool is_provide_block(Parser *p) {
    const Token *t = p_peek(p);
    const char *w;
    size_t k = 2;
    int depth = 1;

    if (t->kind != TK_IDENT || p_peekn(p, 1)->kind != TK_PUNCT || p_peekn(p, 1)->id != P_LPAREN)
        return false;
    w = intern_str(p->ast->in, t->sym, NULL);
    if (!w || strcmp(w, "provide") != 0)
        return false;
    while (depth > 0) {
        const Token *tk = p_peekn(p, k++);
        if (tk->kind == TK_EOF)
            return false;
        if (tk->kind == TK_PUNCT && tk->id == P_LPAREN)
            depth++;
        else if (tk->kind == TK_PUNCT && tk->id == P_RPAREN)
            depth--;
    }
    return p_peekn(p, k)->kind == TK_PUNCT && p_peekn(p, k)->id == P_LBRACE;
}

static const Node *p_provide_block(Parser *p) {
    const Token *at = p_take(p); /* `provide` */
    NodeBuf lets = { 0 };
    const Node *blk;
    Node *out;

    p_expect(p, P_LPAREN);
    while (!p_at(p, P_RPAREN) && p_peek(p)->kind != TK_EOF) {
        const Token *et = p_peek(p);
        const Node *expr = p_expr(p);
        Node *pat = p_node(p, NK_PAT_BIND, et);
        Node *let = p_node(p, NK_LET, et);
        char namebuf[32];
        int nlen = snprintf(namebuf, sizeof namebuf, "__cap_%u", (unsigned)let->id);

        pat->name = intern(p->ast->in, namebuf, nlen > 0 ? (size_t)nlen : 0);
        p_end(p, pat);
        let->aux = LET_CONST;
        let->flags |= NF_USING;
        let->a = pat;
        let->c = expr;
        p_end(p, let);
        p_buf_push(p, &lets, let);
        if (!p_accept(p, P_COMMA))
            break;
    }
    p_expect(p, P_RPAREN);
    blk = p_block(p);
    out = p_node(p, NK_BLOCK, at);
    if (blk && blk->kind == NK_BLOCK) {
        for (uint32_t i = 0; i < blk->list.n; i++)
            p_buf_push(p, &lets, blk->list.v[i]);
        out->a = blk->a;
    }
    out->list = p_freeze(p, &lets);
    return p_end(p, out);
}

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
        /* Q195: a `test` at statement level parses as an item; the HIR layer
           reports E213 after parsing, not the parser. */
        const Node *it = p_item(p);

        p_leave(p);
        return it;
    }
    if (t->kind == TK_KW && (t->id == KW_FN || t->id == KW_STRUCT || t->id == KW_UNION ||
                             t->id == KW_ENUM || t->id == KW_TYPE ||
                             t->id == KW_EXTERN || t->id == KW_PUB)) {
        const Node *it = p_item(p);

        p_leave(p);
        return it;
    }
    if (p->item_block && t->kind == TK_IDENT &&
        t->sym == ast_words(p->ast)->implement) {
        const Node *it = p_item(p);

        p_leave(p);
        return it;
    }
    if (t->kind == TK_IDENT && strcmp(node_text(p->ast, t->sym), "ghost") == 0 &&
        p_peekn(p, 1)->kind == TK_KW &&
        (p_peekn(p, 1)->id == KW_CONST || p_peekn(p, 1)->id == KW_VAR)) {
        const Token *kt;
        Node *n;

        p_take(p); /* ghost */
        kt = p_take(p); /* const | var */
        n = p_node(p, NK_LET, t);
        n->aux = kt->id == KW_CONST ? LET_CONST : LET_VAR;
        n->flags |= NF_GHOST;
        n->a = p_binder(p);
        if (p_accept(p, P_COLON))
            n->b = p_type(p);
        if (p_accept(p, P_ASSIGN))
            n->c = p_expr(p);
        p_expect(p, P_SEMI);
        p_leave(p);
        return p_end(p, n);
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
    if (is_provide_block(p)) {
        const Node *pb = p_provide_block(p);

        p_leave(p);
        return pb;
    }
    if (t->kind == TK_IDENT && t->sym == ast_words(p->ast)->select &&
        p_peekn(p, 1)->kind == TK_PUNCT && p_peekn(p, 1)->id == P_LBRACE) {
        const Node *sel = p_select(p);
        Node *st = p_node(p, NK_EXPR_STMT, t);

        st->a = sel;
        if (!p_accept(p, P_SEMI) && (p_at(p, P_RBRACE) || p_at(p, P_RPAREN)))
            st->flags |= NF_TAIL;
        p_leave(p);
        return p_end(p, st);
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
        const Node *n = p_when(p, p->item_block ? PC_ITEM : PC_STMT);

        p_leave(p);
        return n;
    }
    if (t->kind == TK_KW && t->id == KW_DEFER) {
        Node *n;

        p_take(p);
        n = p_node(p, NK_DEFER, t);
        if (p_accept(p, P_LPAREN)) {
            /* `defer (e) {... }` runs on the Err path; the flag is what the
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
        bool first = true;

        p_expect(p, P_LPAREN);
        if (!p_at(p, P_RPAREN))
            for (;;) {
                const Token *cur = p_peek(p);
                const Token *nxt = p_peekn(p, 1);

                if (first) {
                    first = false;
                    p_buf_push(p, &ops, p_expr(p));
                } else if (cur->kind == TK_KW && cur->id == KW_CONST) {
                    const Token *kw = p_take(p);
                    Node *op = p_node(p, NK_ASM_OP, kw);

                    op->aux = ASM_CONST;
                    op->a = p_expr(p);
                    p_buf_push(p, &ops, p_end(p, op));
                } else if (((cur->kind == TK_KW && cur->id == KW_IN) ||
                            (cur->kind == TK_IDENT &&
                             (strcmp(node_text(p->ast, cur->sym), "out") == 0 ||
                              strcmp(node_text(p->ast, cur->sym), "inout") == 0 ||
                              strcmp(node_text(p->ast, cur->sym), "lateout") == 0))) &&
                           nxt->kind == TK_PUNCT && nxt->id == P_LPAREN) {
                    const Token *kw = p_take(p);
                    Node *op = p_node(p, NK_ASM_OP, kw);
                    const Token *reg;

                    if (kw->kind == TK_KW && kw->id == KW_IN)
                        op->aux = ASM_IN;
                    else if (strcmp(node_text(p->ast, kw->sym), "out") == 0)
                        op->aux = ASM_OUT;
                    else if (strcmp(node_text(p->ast, kw->sym), "inout") == 0)
                        op->aux = ASM_INOUT;
                    else
                        op->aux = ASM_LATEOUT;
                    p_expect(p, P_LPAREN);
                    reg = p_peek(p);
                    if (reg->kind == TK_IDENT) {
                        op->name = p_take(p)->sym;
                    } else if (reg->kind == TK_STRING) {
                        op->name = p_take(p)->sym;
                        op->flags |= NF_RAW;
                    } else {
                        p_fail(p, 114, reg, "expected register class or physical register name");
                    }
                    p_expect(p, P_RPAREN);
                    op->a = p_expr(p);
                    p_buf_push(p, &ops, p_end(p, op));
                } else if (cur->kind == TK_IDENT &&
                           (strcmp(node_text(p->ast, cur->sym), "clobber") == 0 ||
                            strcmp(node_text(p->ast, cur->sym), "options") == 0) &&
                           nxt->kind == TK_PUNCT && nxt->id == P_LPAREN) {
                    const Token *kw = p_take(p);
                    bool is_clob = strcmp(node_text(p->ast, kw->sym), "clobber") == 0;
                    Node *op = p_node(p, NK_ASM_OP, kw);
                    NodeBuf items = { 0 };

                    op->aux = is_clob ? ASM_CLOBBER : ASM_OPTIONS;
                    p_expect(p, P_LPAREN);
                    if (!p_at(p, P_RPAREN))
                        for (;;) {
                            const Token *it = p_peek(p);
                            Node *item;

                            if (is_clob && it->kind == TK_STRING) {
                                p_take(p);
                                item = p_node(p, NK_STRING, it);
                                item->name = it->sym;
                                p_buf_push(p, &items, p_end(p, item));
                            } else if (!is_clob && it->kind == TK_IDENT) {
                                p_take(p);
                                item = p_node(p, NK_IDENT, it);
                                item->name = it->sym;
                                p_buf_push(p, &items, p_end(p, item));
                            } else {
                                p_fail(p, 114, it, is_clob ? "expected clobber register string"
                                                          : "expected asm option name");
                                if (!p_at(p, P_RPAREN) && !p_at(p, P_COMMA))
                                    p_take(p);
                            }
                            if (!p_accept(p, P_COMMA) || p_at(p, P_RPAREN))
                                break;
                        }
                    p_expect(p, P_RPAREN);
                    op->list = p_freeze(p, &items);
                    p_buf_push(p, &ops, p_end(p, op));
                } else {
                    p_buf_push(p, &ops, p_expr(p));
                }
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
            bool blockish = e->kind == NK_SCOPE || e->kind == NK_UNSAFE ||
                            e->kind == NK_BLOCK || e->kind == NK_IF ||
                            e->kind == NK_MATCH;
            /* Any expression whose syntactic form ends in "}" needs no
               trailing ";" in statement position (spec/grammar.md §2.6). */
            const Token *prev_tok = p_prev(p);
            bool ends_brace = prev_tok && prev_tok->kind == TK_PUNCT &&
                              prev_tok->id == P_RBRACE;
            bool pure_splice = e->kind == NK_SPLICE;

            if (!p_accept(p, P_SEMI)) {
                if (!blockish && (p_at(p, P_RBRACE) || p_at(p, P_RPAREN)))
                    tail = true;
                else if (!blockish && !ends_brace && !pure_splice)
                    p_expect(p, P_SEMI);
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
