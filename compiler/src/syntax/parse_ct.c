#include "parser_state.h"

#include <string.h>

#include "ast_priv.h"
#include "codes.h"

const Node *p_splice(Parser *p) {
    const Token *t = p_peek(p);
    Node *n;

    if (t->kind != TK_SPLICE)
        p_unexpected(p, "a splice");
    if (!p->splices)
        p_fail(p, E_103, t, "'$' splice outside a quote");
    p_take(p);
    n = p_node(p, NK_SPLICE, t);
    n->name = t->sym;
    n->span.hi = t->hi;
    return n;
}

const Node *p_toktree_delim(Parser *p, Punct open_p) {
    const Token *t = p_expect(p, open_p);
    uint32_t close = p->close ? p->close[p->i - 1] : UINT32_MAX;
    Node *n;

    if (close == UINT32_MAX)
        p_fail(p, E_104, t, "unbalanced token tree");
    {
        uint32_t first = p->i;
        uint32_t count = close > first ? close - first : 0;
        Token *v = count ? arena_alloc(ast_arena(p->ast), count * sizeof *v) : NULL;

        if (count)
            memcpy(v, p->t + first, count * sizeof *v);
        n = p_node(p, NK_TOKTREE, t);
        n->toks = (TokSlice){ v, count };
        n->span.hi = p->t[close].hi;
        p->i = close + 1;
    }
    return n;
}

const Node *p_toktree(Parser *p) {
    return p_toktree_delim(p, P_LBRACE);
}

const Node *p_quote(Parser *p) {
    const Token *t = p_expect_kw(p, KW_QUOTE);
    Node *n = p_node(p, NK_QUOTE, t);

    n->a = p_toktree(p);
    return p_end(p, n);
}

const Node *p_when(Parser *p, ParseCat cat) {
    const Token *t = p_expect_kw(p, KW_WHEN);
    Node *n = p_node(p, NK_WHEN, t);

    /* The category the form was written in, for the dump and for the rule
       below: NK_WHEN carries it in `aux` (AUX_CAT in the kind table), which
       nothing set (SY-M12). */
    if (cat <= 0xff)
        n->aux = (uint16_t)cat;
    p_expect(p, P_LPAREN);
    n->a = p_cond_expr(p);
    p_expect(p, P_RPAREN);
    n->b = cat == PC_ITEM ? p_item_block(p) : p_block(p);
    if (p_accept_kw(p, KW_ELSE)) {
        if (p_at_kw(p, KW_WHEN))
            n->c = p_when(p, cat);
        else
            n->c = cat == PC_ITEM ? p_item_block(p) : p_block(p);
    } else if (cat == PC_EXPR) {
        /* §3.4: at item and statement level the `else` is optional; in
           expression position the selected branch is the value, so a `when`
           without one has no value and used to be accepted silently. */
        p_fail(p, E_114, p_peek(p), "a 'when' in expression position needs an 'else'");
    }
    return p_end(p, n);
}
