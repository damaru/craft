#include "parser_state.h"

#include <string.h>
#include "ast_priv.h"
#include "codes.h"

static const Node *lit_node(Parser *p, NodeKind k) {
    const Token *t = p_take(p);
    Node *n = p_node(p, k, t);

    switch (k) {
    case NK_INT:
        n->name = t->sym;
        n->val = t->val;
        /* SY-H1: the lexer saturates an integer literal that exceeds u64 and
           marks the token TF_BIGINT (lex_num.c).  The node's value is that
           saturated UINT64_MAX, so without this flag the literal could not be
           told apart from `18446744073709551615` and was silently accepted as
           the maximum value; NF_OVERFLOW is what hir_build_expr.c copies into
           the HIR and what sema/lit.c reports as E313. */
        if (t->flags & TF_BIGINT)
            n->flags |= NF_OVERFLOW;
        break;
    case NK_FLOAT:
        n->name = t->sym;
        n->val = t->val;
        break;
    case NK_STRING:
        n->name = t->sym;
        if (t->flags & TF_RAW)
            n->flags |= NF_RAW;
        break;
    case NK_CHAR:
    case NK_DURATION:
        n->val = t->val;
        break;
    default:
        break;
    }
    n->span.hi = t->hi;
    return n;
}

const Node *p_primary(Parser *p) {
    const Token *t = p_peek(p);

    p_enter(p);
    if (t->kind == TK_PUNCT && t->id == P_AT)
        p_fail(p, E_112, t, "'@' is only valid in 'fn @name' (the deprecated alias for 'comptime fn')");
    switch (t->kind) {
    case TK_INT:
        p_leave(p);
        return lit_node(p, NK_INT);
    case TK_FLOAT:
        p_leave(p);
        return lit_node(p, NK_FLOAT);
    case TK_STRING:
        p_leave(p);
        return lit_node(p, NK_STRING);
    case TK_CHAR:
        p_leave(p);
        return lit_node(p, NK_CHAR);
    case TK_DURATION:
        p_leave(p);
        return lit_node(p, NK_DURATION);
    case TK_SPLICE: {
        Node *n;

        p_take(p);
        if (!p->splices)
            p_fail(p, E_103, t, "'$' splice outside a quote");
        n = p_node(p, NK_SPLICE, t);
        n->name = t->sym;
        n->span.hi = t->hi;
        p_leave(p);
        return n;
    }
    case TK_IDENT: {
        Node *n;

        /* `list` and `map` are contextual words only in a dynamic file
           (§3.1, Q101); anywhere else they are ordinary names, so
           `list[0]` is an index and `map{...}` is not a literal.  The test
           was `t->sym == list`, so a static file could not use either name
           (SY-H2). */
        if (p->dynamic && t->sym == ast_words(p->ast)->list &&
            p_peekn(p, 1)->kind == TK_PUNCT && p_peekn(p, 1)->id == P_LBRACK) {
            const Node *dl = p_dyn_literal(p);

            p_leave(p);
            return dl;
        }
        if (p->dynamic && t->sym == ast_words(p->ast)->map &&
            p_peekn(p, 1)->kind == TK_PUNCT && p_peekn(p, 1)->id == P_LBRACE) {
            const Node *dm = p_dyn_literal(p);

            p_leave(p);
            return dm;
        }
        if (t->sym == ast_words(p->ast)->select &&
            ((p_peekn(p, 1)->kind == TK_PUNCT && p_peekn(p, 1)->id == P_LBRACE) ||
             (p_peekn(p, 1)->kind == TK_IDENT &&
              strcmp(intern_str(p->ast->in, p_peekn(p, 1)->sym, NULL), "biased") == 0 &&
              p_peekn(p, 2)->kind == TK_PUNCT && p_peekn(p, 2)->id == P_LBRACE))) {
            const Node *sel = p_select(p);

            p_leave(p);
            return sel;
        }
        p_take(p);
        n = p_node(p, NK_IDENT, t);
        n->name = t->sym;
        n->span.hi = t->hi;
        p_leave(p);
        return n;
    }
    case TK_UNDERSCORE:
        p_take(p);
        p_fail(p, E_114, t, "'_' is not an expression");
    case TK_KW:
        switch ((Kw)t->id) {
        case KW_TRUE: {
            Node *n;

            p_take(p);
            n = p_node(p, NK_BOOL, t);
            n->val = 1;
            n->span.hi = t->hi;
            p_leave(p);
            return n;
        }
        case KW_FALSE: {
            Node *n;

            p_take(p);
            n = p_node(p, NK_BOOL, t);
            n->val = 0;
            n->span.hi = t->hi;
            p_leave(p);
            return n;
        }
        case KW_NULL: {
            Node *n;

            p_take(p);
            n = p_node(p, NK_NULL, t);
            n->span.hi = t->hi;
            p_leave(p);
            return n;
        }
        case KW_WHEN: {
            const Node *e = p_when(p, PC_EXPR);

            p_leave(p);
            return e;
        }
        case KW_IF: {
            const Node *e = p_if(p);

            p_leave(p);
            return e;
        }
        case KW_MATCH: {
            const Node *e = p_match(p);

            p_leave(p);
            return e;
        }
        case KW_START: {
            const Token *kt = p_take(p);
            Node *n = p_node(p, NK_START, kt);

            n->a = p_unary(p);
            p_leave(p);
            return p_end(p, n);
        }
        case KW_SPAWN: {
            const Token *kt = p_take(p);
            Node *n = p_node(p, NK_SPAWN, kt);

            n->a = p_unary(p);
            p_leave(p);
            return p_end(p, n);
        }
        case KW_UNSAFE: {
            const Token *kt = p_take(p);
            Node *n = p_node(p, NK_UNSAFE, kt);

            n->b = p_block(p);
            p_leave(p);
            return p_end(p, n);
        }
        case KW_SCOPE: {
            const Token *kt = p_take(p);
            Node *n = p_node(p, NK_SCOPE, kt);

            if (p_at_word(p, ast_words(p->ast)->timeout)) {
                p_take(p);
                p_expect(p, P_LPAREN);
                n->a = p_expr(p);
                p_expect(p, P_RPAREN);
            }
            n->b = p_block(p);
            p_leave(p);
            return p_end(p, n);
        }
        case KW_QUOTE: {
            const Node *e = p_quote(p);

            p_leave(p);
            return e;
        }
        case KW_SIZEOF:
        case KW_ALIGNOF: {
            Node *n;

            p_take(p);
            n = p_node(p, t->id == KW_SIZEOF ? NK_SIZEOF : NK_ALIGNOF, t);
            p_expect(p, P_LPAREN);
            n->a = p_type(p);
            p_expect(p, P_RPAREN);
            p_leave(p);
            return p_end(p, n);
        }
        default:
            break;
        }
        break;
    case TK_PUNCT:
        if (t->id == P_LPAREN) {
            const Node *e = p_paren(p);

            p_leave(p);
            return e;
        }
        if (t->id == P_LBRACE) {
            const Node *b = p_block(p);

            p_leave(p);
            return b;
        }
        if (t->id == P_LBRACK) {
            NodeBuf elems = { 0 };
            Node *n;
            uint8_t saved = p->allow_assign;

            p->allow_assign = 0;
            p_take(p);
            while (!p_at(p, P_RBRACK) && !p_at(p, P_DOTDOT) && p_peek(p)->kind != TK_EOF) {
                p_buf_push(p, &elems, p_expr(p));
                if (!p_accept(p, P_COMMA))
                    break;
            }
            p->allow_assign = saved;
            n = p_node(p, NK_ARRAY_LIT, t);
            if (p_accept(p, P_DOTDOT))
                n->flags |= NF_ZERO_FILL;
            p_expect(p, P_RBRACK);
            n->list = p_freeze(p, &elems);
            p_leave(p);
            return p_end(p, n);
        }
        break;
    default:
        break;
    }
    p_unexpected(p, "an expression");
}
