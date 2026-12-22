#include "parser_state.h"

#include <string.h>

#include "ast_priv.h"
#include "strbuf.h"
#include "codes.h"

const Node *p_binder(Parser *p) {
    const Token *t = p_peek(p);
    Node *n;

    if (t->kind == TK_KW && t->id != KW_TRUE && t->id != KW_FALSE)
        p_fail(p, E_113, t, "'%s' is a reserved word", kw_name((Kw)t->id));

    if (t->kind == TK_UNDERSCORE) {
        p_take(p);
        n = p_node(p, NK_PAT_WILD, t);
        n->span.hi = t->hi;
        return n;
    }
    if (t->kind == TK_SPLICE) {
        Node *sp;

        p_take(p);
        if (!p->splices)
            p_fail(p, E_103, t, "'$' splice outside a quote");
        sp = p_node(p, NK_SPLICE, t);
        sp->name = t->sym;
        sp->span.hi = t->hi;
        n = p_node(p, NK_PAT_BIND, t);
        n->e = p_end(p, sp);
        n->span.hi = t->hi;
        return p_end(p, n);
    }
    if (t->kind == TK_IDENT) {
        NodeBuf segs = { 0 };
        size_t nseg = 0;

        for (;;) {
            const Token *id = p_take(p);
            Node *seg = p_node(p, NK_IDENT, id);

            seg->name = id->sym;
            seg->span.hi = id->hi;
            p_buf_push(p, &segs, p_end(p, seg));
            nseg++;
            if (!(p_at(p, P_DOT) && p_peekn(p, 1)->kind == TK_IDENT))
                break;
            p_take(p);
        }
        if (nseg == 1 && !p_at(p, P_LPAREN) && !p_at(p, P_LBRACE)) {
            n = p_node(p, NK_PAT_BIND, t);
            n->name = t->sym;
            n->span.hi = t->hi;
            return n;
        }
        {
            Node *path = p_node(p, NK_PATH, t);
            Node *variant = p_node(p, NK_PAT_VARIANT, t);
            Sb name;

            path->list = p_freeze(p, &segs);
            sb_init(&name);
            for (uint32_t i = 0; i < path->list.n; i++) {
                if (i)
                    sb_putc(&name, '.');
                sb_puts(&name, node_text(p->ast, path->list.v[i]->name));
            }
            path->name = intern(ast_interner(p->ast), sb_str(&name), sb_len(&name));
            sb_free(&name);
            variant->a = p_end(p, path);
            if (p_at(p, P_LBRACE)) {
                NodeBuf flds = { 0 };

                variant->kind = NK_PAT_STRUCT;
                p_take(p);
                while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
                    const Token *ft = p_peek(p);
                    Node *fp;

                    if (p_accept(p, P_DOTDOT)) {
                        variant->flags |= NF_REST;
                        break;
                    }
                    fp = p_node(p, NK_FIELD_PAT, ft);
                    fp->name = p_ident(p);
                    if (p_accept(p, P_COLON))
                        fp->a = p_pattern(p);
                    p_buf_push(p, &flds, p_end(p, fp));
                    if (!p_accept(p, P_COMMA))
                        break;
                }
                p_expect(p, P_RBRACE);
                variant->list = p_freeze(p, &flds);
                return p_end(p, variant);
            }
            if (p_accept(p, P_LPAREN)) {
                NodeBuf args = { 0 };

                if (!p_at(p, P_RPAREN))
                    for (;;) {
                        p_buf_push(p, &args, p_pattern(p));
                        if (!p_accept(p, P_COMMA))
                            break;
                    }
                p_expect(p, P_RPAREN);
                variant->list = p_freeze(p, &args);
            } else {
                variant->flags |= NF_BARE;
            }
            return p_end(p, variant);
        }
    }
    if (t->kind == TK_PUNCT && t->id == P_LPAREN) {
        NodeBuf elems = { 0 };

        bool trailing = false;

        p_take(p);
        if (!p_at(p, P_RPAREN))
            for (;;) {
                p_buf_push(p, &elems, p_binder(p));
                if (!p_accept(p, P_COMMA))
                    break;
                trailing = true;
                if (p_at(p, P_RPAREN))
                    break;
            }
        p_expect(p, P_RPAREN);
        if (elems.n < 2 || (elems.n == 1 && trailing))
            p_fail(p, E_111, t, "a tuple binder needs two or more elements");
        n = p_node(p, NK_PAT_TUPLE, t);
        n->list = p_freeze(p, &elems);
        return p_end(p, n);
    }
    if (t->kind == TK_PUNCT && t->id == P_MINUS) {
        const Token *vt;

        p_take(p);
        vt = p_peek(p);
        if (vt->kind != TK_INT)
            p_unexpected(p, "an integer literal");
        {
            Node *lit = p_node(p, NK_INT, vt);
            Node *pat = p_node(p, NK_PAT_LIT, t);

            lit->name = p_take(p)->sym;
            lit->val = vt->val;
            lit->flags |= NF_NEG;
            pat->a = p_end(p, lit);
            return p_end(p, pat);
        }
    }
    if (t->kind == TK_INT || t->kind == TK_CHAR || t->kind == TK_STRING ||
        t->kind == TK_KW) {
        const Node *lit = p_primary(p);
        Node *pat = p_node(p, NK_PAT_LIT, t);

        pat->a = lit;
        return p_end(p, pat);
    }
    p_unexpected(p, "a pattern");
}

/* One alternative of an or_pattern: a binder, or a range `lo..hi` / `lo..=hi`
 * over binders or literals. The range is part of the alternative, so every
 * branch of `1..=5 | 10..=20` may be a range; before, only the first could
 * and the second `..=` was left in the stream (SY-borrowck). */
static const Node *p_alt(Parser *p) {
    const Node *first = p_binder(p);

    if (p_at(p, P_DOTDOT) || p_at(p, P_DOTDOTEQ)) {
        Node *r = p_node(p, NK_PAT_RANGE, p_peek(p));

        if (p_accept(p, P_DOTDOTEQ))
            r->flags |= NF_INCL;
        else
            p_take(p);
        r->a = first;
        r->b = p_binder(p);
        return p_end(p, r);
    }
    return first;
}

const Node *p_pattern(Parser *p) {
    const Node *first;
    NodeBuf alts = { 0 };
    Node *or_pat;

    p_enter(p);
    first = p_alt(p);
    if (!p_at(p, P_PIPE)) {
        p_leave(p);
        return first;
    }
    p_buf_push(p, &alts, first);
    while (p_accept(p, P_PIPE))
        p_buf_push(p, &alts, p_alt(p));
    or_pat = p_node(p, NK_PAT_OR, p_peek(p));
    or_pat->list = p_freeze(p, &alts);
    p_leave(p);
    return p_end(p, or_pat);
}
