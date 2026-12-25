#include "parser_state.h"

#include "ast_priv.h"
#include "codes.h"

static int unop_of(Punct id) {
    switch (id) {
    case P_MINUS: return UN_NEG;
    case P_BANG: return UN_NOT;
    case P_TILDE: return UN_BITNOT;
    case P_AMP: return UN_ADDR;
    case P_CARET: return UN_MUTADDR;
    case P_STAR: return UN_DEREF;
    default: return 0;
    }
}

const Node *p_postfix(Parser *p) {
    const Node *e = p_primary(p);

    for (;;) {
        const Token *t = p_peek(p);

        if (t->kind == TK_PUNCT &&
            (t->id == P_ASSIGN || t->id == P_PLUSEQ || t->id == P_MINUSEQ ||
             t->id == P_STAREQ || t->id == P_SLASHEQ || t->id == P_PERCENTEQ ||
             t->id == P_AMPEQ || t->id == P_PIPEEQ || t->id == P_CARETEQ ||
             t->id == P_SHLEQ || t->id == P_SHREQ)) {
            if (!p->allow_assign)
                p_fail(p, E_107, t, "assignment is a statement, not an expression");
            p->allow_assign = 0;
            break;
        }

        if (t->kind == TK_PUNCT && t->id == P_LPAREN) {
            Node *n;

            p_take(p);
            n = p_node(p, NK_CALL, t);
            n->a = e;
            n->list = p_args(p);
            e = p_end(p, n);
            continue;
        }
        if (t->kind == TK_PUNCT && t->id == P_LBRACK) {
            Node *n;
            /* The index is a subexpression: an assignment there is not the
               one assignment a statement may make, so it must be rejected by
               the postfix guard (E107) rather than left in the stream, where
               it surfaced as `E114: expected ], found =` (SY-proof). */
            uint8_t saved = p->allow_assign;

            p->allow_assign = 0;
            p_take(p);
            n = p_node(p, NK_INDEX, t);
            n->a = e;
            if (p_at(p, P_DOTDOT) || p_at(p, P_DOTDOTEQ)) {
                n->kind = NK_RANGE_INDEX;
                if (p_accept(p, P_DOTDOTEQ))
                    n->flags |= NF_INCL;
                else
                    p_take(p);
                if (!p_at(p, P_RBRACK))
                    n->c = p_expr(p);
            } else {
                n->b = p_expr(p);
                if (p_at(p, P_DOTDOT) || p_at(p, P_DOTDOTEQ)) {
                    n->kind = NK_RANGE_INDEX;
                    if (p_accept(p, P_DOTDOTEQ))
                        n->flags |= NF_INCL;
                    else
                        p_take(p);
                    if (!p_at(p, P_RBRACK))
                        n->c = p_expr(p);
                }
            }
            p_expect(p, P_RBRACK);
            p->allow_assign = saved;
            e = p_end(p, n);
            continue;
        }
        if (t->kind == TK_PUNCT && t->id == P_DOT && p_peekn(p, 1)->kind == TK_INT) {
            Node *n;

            p_take(p);
            n = p_node(p, NK_TUPLE_FIELD, t);
            n->a = e;
            n->val = p_take(p)->val;
            e = p_end(p, n);
            continue;
        }
        if (t->kind == TK_PUNCT && t->id == P_DOT &&
            (p_peekn(p, 1)->kind == TK_IDENT || p_peekn(p, 1)->kind == TK_KW)) {
            Node *n;

            p_take(p);
            n = p_node(p, NK_DOT, t);
            n->a = e;
            n->name = p_take(p)->sym;
            e = p_end(p, n);
            continue;
        }
        if (t->kind == TK_PUNCT && t->id == P_DOT && p_peekn(p, 1)->kind == TK_SPLICE) {
            Node *n;

            p_take(p);
            n = p_node(p, NK_DOT, t);
            n->a = e;
            n->b = p_splice(p);
            e = p_end(p, n);
            continue;
        }
        if (t->kind == TK_PUNCT && t->id == P_BANG &&
            (e->kind == NK_IDENT || e->kind == NK_PATH || e->kind == NK_DOT)) {
            const Token *t2 = p_peekn(p, 1);
            if (t2->kind == TK_PUNCT &&
                (t2->id == P_LPAREN || t2->id == P_LBRACE || t2->id == P_LBRACK)) {
                Node *q, *call;
                const Node **arg;

                p_take(p);
                q = p_node(p, NK_QUOTE, t);
                q->a = p_toktree_delim(p, (Punct)t2->id);
                (void)p_end(p, q);
                call = p_node(p, NK_CALL, t);
                call->flags |= NF_MACRO_CALL;
                call->a = e;
                arg = arena_alloc(ast_arena(p->ast), sizeof *arg);
                arg[0] = q;
                call->list = (NodeList){ arg, 1 };
                e = p_end(p, call);
                continue;
            }
        }
        if (t->kind == TK_PUNCT && t->id == P_QUESTION) {
            Node *n;

            p_take(p);
            n = p_node(p, NK_TRY, t);
            n->a = e;
            e = p_end(p, n);
            continue;
        }
        if (t->kind == TK_PUNCT && t->id == P_LBRACE && p->nostruct &&
            !(e->flags & NF_PAREN) && p_peekn(p, 1)->kind == TK_IDENT &&
            p_peekn(p, 2)->kind == TK_PUNCT && p_peekn(p, 2)->id == P_COLON)
            p_fail(p, E_105, t, "a struct literal in a condition needs parentheses");
        if (t->kind == TK_PUNCT && t->id == P_LBRACE && !p->nostruct && !(e->flags & NF_PAREN) &&
            (e->kind == NK_PATH || e->kind == NK_CALL || e->kind == NK_IDENT ||
             e->kind == NK_DOT || e->kind == NK_TY_APP || e->kind == NK_SPLICE)) {
            Node *n = p_node(p, NK_STRUCT_LIT, t);
            NodeBuf fields = { 0 };

            p_take(p);
            n->a = e;
            while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
                const Token *ft = p_peek(p);
                Node *f;
                uint8_t saved;

                if (p_accept(p, P_DOTDOT)) {
                    n->val = 1;
                    if (!p_at(p, P_RBRACE)) {
                        saved = p->allow_assign;
                        p->allow_assign = 0;
                        n->b = p_expr(p);
                        p->allow_assign = saved;
                    }
                    break;
                }
                if (ft->kind == TK_SPLICE &&
                    !(p_peekn(p, 1)->kind == TK_PUNCT && p_peekn(p, 1)->id == P_COLON)) {
                    Node *sp = (Node *)p_splice(p);

                    p_buf_push(p, &fields, p_end(p, sp));
                    if (!p_accept(p, P_COMMA))
                        break;
                    continue;
                }
                f = p_node(p, NK_FIELD_INIT, ft);
                saved = p->allow_assign;
                if (ft->kind == TK_SPLICE)
                    f->b = p_splice(p);
                else
                    f->name = p_ident(p);
                if (ft->kind == TK_SPLICE) {
                    p_expect(p, P_COLON);
                    p->allow_assign = 0;
                    f->a = p_expr(p);
                    p->allow_assign = saved;
                } else if (!p_accept(p, P_COLON)) {
                    Node *v = p_node(p, NK_IDENT, ft);

                    v->name = f->name;
                    f->a = p_end(p, v);
                } else {
                    p->allow_assign = 0;
                    f->a = p_expr(p);
                    p->allow_assign = saved;
                }
                p_buf_push(p, &fields, p_end(p, f));
                if (!p_accept(p, P_COMMA))
                    break;
            }
            p_expect(p, P_RBRACE);
            n->list = p_freeze(p, &fields);
            e = p_end(p, n);
            continue;
        }
        break;
    }
    return e;
}

/* prefix_level (grammar.md §2.8, level 2): a prefix operator applies to a
   prefix expression, so the recursion stays here rather than through
   p_unary, which owns the looser `as` level. */
static const Node *prefix(Parser *p) {
    const Token *t = p_peek(p);

    p_enter(p);
    if (t->kind == TK_PUNCT) {
        int op = unop_of((Punct)t->id);

        if (op) {
            Node *n;

            p_take(p);
            n = p_node(p, NK_UNARY, t);
            n->aux = (uint16_t)op;
            n->a = prefix(p);
            p_leave(p);
            return p_end(p, n);
        }
    }
    {
        const Node *e = p_postfix(p);

        p_leave(p);
        return e;
    }
}

/* cast_level (grammar.md §2.8, level 3): `x as T { "as" type }`. The prefix
   operators bind tighter than `as`, so `-x as T` is `(-x) as T` and
   `&x as T` is `(&x) as T` (language.md §7.1, Q134). */
const Node *p_unary(Parser *p) {
    const Node *e = prefix(p);

    for (;;) {
        const Token *t = p_peek(p);
        Node *n;

        if (t->kind != TK_KW || t->id != KW_AS)
            break;
        p_take(p);
        n = p_node(p, NK_CAST, t);
        n->a = e;
        n->b = p_cast_type(p);
        e = p_end(p, n);
    }
    return e;
}
