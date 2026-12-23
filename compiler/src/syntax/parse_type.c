#include "parser_state.h"

#include <string.h>

#include "ast_priv.h"
#include "codes.h"
#include "strbuf.h"

static const Node *mk_ident(Parser *p, const Token *t) {
    Node *n = p_node(p, NK_IDENT, t);

    n->name = t->sym;
    n->span.hi = t->hi;
    return n;
}

const Node *p_path(Parser *p) {
    Node *n;
    NodeBuf segs = { 0 };
    Sb name;

    if (p_peek(p)->kind != TK_IDENT)
        p_unexpected(p, "a path");
    n = p_node(p, NK_PATH, p_peek(p));
    sb_init(&name);
    for (;;) {
        const Token *t = p_take(p);

        p_buf_push(p, &segs, mk_ident(p, t));
        if (name.n)
            sb_putc(&name, '.');
        sb_puts(&name, node_text(p->ast, t->sym));
        if (!p_at(p, P_DOT) || p_peekn(p, 1)->kind != TK_IDENT)
            break;
        p_take(p);
    }
    n->name = intern(ast_interner(p->ast), sb_str(&name), sb_len(&name));
    sb_free(&name);
    n->list = p_freeze(p, &segs);
    return p_end(p, n);
}

static const Node *p_prefix_level(Parser *p);

/* Collect consecutive prefix constructors (`&`, `^`, `own`, `ptr`, `gc`,
 * `ref`, `mut`) iteratively so arbitrarily deep pointer chains (e.g. 10,000
 * levels of `ptr`) do not overflow the C stack or hit p->depth. */
static bool try_prefix_word(Parser *p, const Token *t) {
    static const char *const words[] = { "own", "ptr", "gc", "ref", "mut" };
    const char *text = node_text(p->ast, t->sym);

    if (strcmp(text, "typeof") == 0 && p_peekn(p, 1)->kind == TK_PUNCT &&
        p_peekn(p, 1)->id == P_LPAREN)
        return false;

    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++) {
        if (strcmp(text, words[i]) == 0) {
            const Token *nx = p_peekn(p, 1);

            if (nx->kind != TK_PUNCT)
                return true;
            if (nx->id == P_LPAREN || nx->id == P_LBRACK || nx->id == P_AMP ||
                nx->id == P_CARET || nx->id == P_ANDAND || nx->id == P_COLON)
                return true;
        }
    }
    return false;
}

static const Node *wrap_prefixes(Parser *p, Node **pfx, uint32_t npfx, const Node *inner) {
    const Node *cur = inner;

    for (uint32_t i = npfx; i > 0; i--) {
        Node *w = pfx[i - 1];

        w->a = cur;
        cur = p_end(p, w);
    }
    return cur;
}

static const Node *p_prefix_level(Parser *p) {
    Node **pfx = NULL;
    uint32_t npfx = 0, cappfx = 0;
    const Token *t;
    Node *n;

    for (;;) {
        t = p_peek(p);
        if (t->kind == TK_PUNCT && (t->id == P_AMP || t->id == P_CARET)) {
            Node *w = p_node(p, NK_TY_PREFIX, t);
            const Token *op = p_take(p);

            if (op->id == P_AMP) {
                w->aux = TYPFX_AMP;
                w->name = intern(ast_interner(p->ast), "&", 1);
            } else {
                w->aux = TYPFX_CARET;
                w->name = intern(ast_interner(p->ast), "^", 1);
            }
            if (npfx == cappfx) {
                uint32_t ncap = cappfx ? cappfx * 2 : 8;
                Node **nv = arena_alloc(p->tmp, (size_t)ncap * sizeof *nv);

                if (npfx)
                    memcpy(nv, pfx, (size_t)npfx * sizeof *nv);
                pfx = nv;
                cappfx = ncap;
            }
            pfx[npfx++] = w;
            continue;
        }
        if (t->kind == TK_KW && t->id == KW_CONST) {
            Node *w = p_node(p, NK_TY_PREFIX, t);

            p_take(p);
            w->aux = TYPFX_CONST;
            w->name = intern(ast_interner(p->ast), "const", 5);
            if (npfx == cappfx) {
                uint32_t ncap = cappfx ? cappfx * 2 : 8;
                Node **nv = arena_alloc(p->tmp, (size_t)ncap * sizeof *nv);

                if (npfx)
                    memcpy(nv, pfx, (size_t)npfx * sizeof *nv);
                pfx = nv;
                cappfx = ncap;
            }
            pfx[npfx++] = w;
            continue;
        }
        if (t->kind == TK_IDENT && try_prefix_word(p, t)) {
            const char *text = node_text(p->ast, t->sym);
            uint32_t close = p->close ? p->close[p->i + 1] : UINT32_MAX;
            Node *w;

            if (p_peekn(p, 1)->kind == TK_PUNCT && p_peekn(p, 1)->id == P_LPAREN &&
                close != UINT32_MAX && close + 1 < p->n && p->t[close + 1].kind == TK_PUNCT &&
                p->t[close + 1].id == P_ARROW)
                p_fail(p, E_114, p_peekn(p, 1),
                       "a function type after '%s' needs parentheses", text);
            p_take(p);
            w = p_node(p, NK_TY_PREFIX, t);
            w->aux = TYPFX_WORD;
            w->name = t->sym;
            if (npfx == cappfx) {
                uint32_t ncap = cappfx ? cappfx * 2 : 8;
                Node **nv = arena_alloc(p->tmp, (size_t)ncap * sizeof *nv);

                if (npfx)
                    memcpy(nv, pfx, (size_t)npfx * sizeof *nv);
                pfx = nv;
                cappfx = ncap;
            }
            pfx[npfx++] = w;
            continue;
        }
        break;
    }

    p_enter(p);
    switch (t->kind) {
    case TK_PUNCT:
        if (t->id == P_ANDAND) {
            /* `&&` is one token (logical AND) and the type grammar has no
               `&&T`: prefix_type = prefix_op prefix_type with `&` as one
               prefix_op. The arm used to build the same node as `&T`, so a
               doubled borrow marker was silently reduced to one and sema
               never saw what the source said (SY-H4). */
            p_fail(p, E_114, t, "'&&' is not a type prefix; write '& &T'");
        }
        if (t->id == P_LBRACK) {
            p_take(p);
            if (p_accept(p, P_RBRACK)) {
                n = p_node(p, NK_TY_SLICE, t);
                n->a = p_type(p);
            } else {
                n = p_node(p, NK_TY_ARRAY, t);
                n->a = p_expr(p);
                p_expect(p, P_RBRACK);
                n->b = p_type(p);
            }
            p_leave(p);
            return wrap_prefixes(p, pfx, npfx, p_end(p, n));
        }
        if (t->id == P_LPAREN) {
            NodeBuf elems = { 0 };

            p_take(p);
            if (p_at(p, P_RPAREN)) {
                p_take(p);
                if (p_at(p, P_ARROW)) {
                    p_take(p);
                    n = p_node(p, NK_TY_FN, t);
                    n->a = p_type(p);
                    p_leave(p);
                    return wrap_prefixes(p, pfx, npfx, p_end(p, n));
                }
                n = p_node(p, NK_TY_TUPLE, t);
                p_leave(p);
                return wrap_prefixes(p, pfx, npfx, p_end(p, n));
            } else {
                bool trailing = false;

                for (;;) {
                    p_buf_push(p, &elems, p_type(p));
                    if (!p_accept(p, P_COMMA))
                        break;
                    trailing = true;
                    if (p_at(p, P_RPAREN))
                        break;
                }
                p_expect(p, P_RPAREN);
                if (elems.n == 1 && trailing)
                    p_fail(p, E_111, t, "a tuple needs two or more elements");
            }
            if (p_accept(p, P_ARROW)) {
                n = p_node(p, NK_TY_FN, t);
                n->list = p_freeze(p, &elems);
                n->a = p_type(p);
                p_leave(p);
                return wrap_prefixes(p, pfx, npfx, p_end(p, n));
            }
            {
                Node *core;

                if (elems.n == 1) {
                    core = (Node *)elems.v[0];
                    core->flags |= NF_PAREN;
                } else {
                    core = p_node(p, NK_TY_TUPLE, t);
                    core->list = p_freeze(p, &elems);
                }
                p_end(p, core);
                p_leave(p);
                return wrap_prefixes(p, pfx, npfx, core);
            }
        }
        break;
    case TK_KW:
        if (t->id == KW_SIZEOF || t->id == KW_ALIGNOF) {
            p_take(p);
            n = p_node(p, t->id == KW_SIZEOF ? NK_SIZEOF : NK_ALIGNOF, t);
            p_expect(p, P_LPAREN);
            n->a = p_type(p);
            p_expect(p, P_RPAREN);
            p_leave(p);
            return wrap_prefixes(p, pfx, npfx, p_end(p, n));
        }
        break;
    default:
        break;
    }

    if (t->kind == TK_SPLICE) {
        const Node *sp = p_splice(p);

        if (p_at(p, P_LPAREN)) {
            Node *app = p_node(p, NK_TY_APP, t);

            app->a = sp;
            app->list = p_type_args(p);
            p_leave(p);
            return wrap_prefixes(p, pfx, npfx, p_end(p, app));
        }
        p_leave(p);
        return wrap_prefixes(p, pfx, npfx, p_end(p, (Node *)sp));
    }
    if (t->kind == TK_IDENT) {
        const char *text = node_text(p->ast, t->sym);

        /* `typeof` is contextual (Q199): in a type position it is a type only
           when it is immediately followed by `(`; anywhere else it is an
           ordinary identifier. */
        if (strcmp(text, "typeof") == 0 && p_peekn(p, 1)->kind == TK_PUNCT &&
            p_peekn(p, 1)->id == P_LPAREN) {
            p_take(p);
            n = p_node(p, NK_TY_TYPEOF, t);
            p_expect(p, P_LPAREN);
            n->a = p_expr(p);
            p_expect(p, P_RPAREN);
            p_leave(p);
            return wrap_prefixes(p, pfx, npfx, p_end(p, n));
        }
        {
        const Node *path = p_path(p);

        if (p_at(p, P_LPAREN)) {
            NodeList targs = p_type_args(p);

            n = p_node(p, NK_TY_APP, t);
            n->a = path;
            n->list = targs;
            p_leave(p);
            return wrap_prefixes(p, pfx, npfx, p_end(p, n));
        }
        p_leave(p);
        return wrap_prefixes(p, pfx, npfx, path);
        }
    }
    if (t->kind == TK_KW && t->id == KW_STATIC) {
        p_take(p);
        n = p_node(p, NK_LIFETIME, t);
        n->name = intern(ast_interner(p->ast), "static", 6);
        p_leave(p);
        return wrap_prefixes(p, pfx, npfx, p_end(p, n));
    }
    /* A refinement category (§3.2, §3.5): `type`, `expr`, `ident`, `stmt`,
       `decl`, `pattern`, `block`. They are written like type names and
       resolve in the prelude; a run-time use is E608. */
    if (t->kind == TK_KW && t->id == KW_TYPE) {
        NodeBuf segs = { 0 };
        Node *id;

        p_take(p);
        n = p_node(p, NK_PATH, t);
        n->name = intern(ast_interner(p->ast), "type", 4);
        id = (Node *)mk_ident(p, t);
        id->name = n->name;
        p_buf_push(p, &segs, p_end(p, id));
        n->list = p_freeze(p, &segs);
        p_leave(p);
        return wrap_prefixes(p, pfx, npfx, p_end(p, n));
    }
    if (t->kind == TK_UNDERSCORE) {
        p_take(p);
        n = p_node(p, NK_TY_HOLE, t);
        p_leave(p);
        return wrap_prefixes(p, pfx, npfx, p_end(p, n));
    }
    p_unexpected(p, "a type");
}

/* type = fn_type | result_type; result_type = prefix_type [ "or" prefix_type ].
 * Every prefix form may be the left operand, which the two copies of this
 * tail (one after a path, one after a parenthesised group) did not allow:
 * `[]u8 or Err`, `&T or Err` and `own T or Err` left the `or` in the stream
 * (SY-H5). Non-associative: the right operand is again a prefix_type, so a
 * second `or` is a chain error. */
const Node *p_type(Parser *p) {
    const Node *lhs = p_prefix_level(p);
    Node *res;

    if (!p_at_kw(p, KW_OR) || p->no_or_type)
        return lhs;
    if (lhs->kind == NK_TY_RESULT && !(lhs->flags & NF_PAREN))
        p_fail(p, E_106, p_peek(p), "'or' does not chain");
    p_take(p);
    res = p_node(p, NK_TY_RESULT, p_prev(p));
    res->a = lhs;
    res->b = p_prefix_level(p);
    /* The right operand is a prefix_type, so a further `or` is a chain:
       `u8 or Err or X` needs parentheses (§2.1, E106). */
    if (p_at_kw(p, KW_OR))
        p_fail(p, E_106, p_peek(p), "'or' does not chain");
    return p_end(p, res);
}

bool p_type_start(const Token *t) {
    if (t->kind == TK_IDENT || t->kind == TK_UNDERSCORE)
        return true;
    if (t->kind == TK_KW)
        return t->id == KW_SIZEOF || t->id == KW_ALIGNOF ||
               t->id == KW_TYPE || t->id == KW_STATIC;
    if (t->kind == TK_PUNCT)
        return t->id == P_LPAREN || t->id == P_LBRACK || t->id == P_AMP || t->id == P_CARET;
    return false;
}

const Node *p_cast_type(Parser *p) {
    uint8_t saved = p->no_or_type;
    const Node *t;

    p->no_or_type = 1;
    t = p_type(p);
    p->no_or_type = saved;
    return t;
}
