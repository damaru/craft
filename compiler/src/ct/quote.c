#include "ct_int.h"

#include <string.h>

#include "sema/sema.h"
#include "syntax/parser.h"

struct CtQuoteEntry {
    const Node *tree;
    int cat;
    const Node *tmpl;                            /* NULL after a failed parse */
    CtQuoteEntry *next;
};

static const char *const cat_names[] = {
    "file", "item", "item list", "statement", "statement list", "block",
    "expression", "type", "pattern", "identifier", "parameter list",
    "argument list", "type argument list", "constraint list",
    "field initializer list", "array element list", "tuple element list",
    "match arm list"
};

const char *ct_parse_cat_name(int cat) {
    if (cat < 0 || (size_t)cat >= sizeof cat_names / sizeof cat_names[0])
        return "syntax";
    return cat_names[cat];
}

void ct_quote_error(Sema *s, Pos at, int cat, int elem) {
    if (elem >= 0)
        sema_diag(s, SEV_ERROR, 605, at, 0,
                  "quote body does not parse as %s: splice element %d",
                  ct_parse_cat_name(cat), elem);
    else
        sema_diag(s, SEV_ERROR, 605, at, 0,
                  "quote body does not parse as %s", ct_parse_cat_name(cat));
}

/* The parser reports syntax errors to the Ast it is given.  Parse into a
 * scratch Ast that shares the real arena, interner and source map, then throw
 * those diagnostics away: a quote body that does not parse is E605, not a
 * sequence of E100-range syntax errors, and a failed parse must not abort.
 *
 * ct_quote_try_toks is the same parse without the diagnostic: splice_seq.c
 * tries more than one reading of one token run (Q152, Option B) and must not
 * report a failed attempt, so it reports E605 once, at the splice. */
const Node *ct_quote_try_toks(Sema *s, const Token *v, uint32_t ntok, int cat) {
    Ast *tast;
    Diags *td;
    ParseOpts po;
    const Node *out;
    bool ok;

    if (!s)
        return NULL;
    td = diags_new(ast_srcmap(s->ast));
    tast = ast_new(ast_arena(s->ast), ast_interner(s->ast), ast_srcmap(s->ast), td);
    memset(&po, 0, sizeof po);
    po.splices = true;
    out = parse_tokens(tast, v, ntok, (ParseCat)cat, 0, &po);
    ok = out != NULL && diags_count(td, SEV_ERROR) == 0;
    ast_free(tast);
    diags_free(td);
    return ok ? out : NULL;
}

const Node *ct_quote_parse_toks(Sema *s, const Token *v, uint32_t ntok, int cat, Pos at, int elem) {
    const Node *out = ct_quote_try_toks(s, v, ntok, cat);

    if (!out)
        ct_quote_error(s, at, cat, elem);
    return out;
}

const Node *ct_quote_template(Sema *s, CtQuoteCache **cache, const Node *quote, int cat, Pos at) {
    const Node *tree;
    CtQuoteEntry *e;
    const Node *tmpl;

    if (!quote)
        return NULL;
    tree = quote->kind == NK_QUOTE ? quote->a : quote;
    if (!tree || tree->kind != NK_TOKTREE) {
        ct_quote_error(s, at, cat, -1);
        return NULL;
    }
    if (cache) {
        if (!*cache) {
            *cache = arena_alloc(s->arena, sizeof **cache);
            memset(*cache, 0, sizeof **cache);
        }
        for (e = (*cache)->head; e; e = e->next)
            if (e->tree == tree && e->cat == cat)
                return e->tmpl;
    }
    tmpl = ct_quote_parse_toks(s, tree->toks.v, tree->toks.n, cat, at, -1);
    if (cache) {
        e = arena_alloc(s->arena, sizeof *e);
        memset(e, 0, sizeof *e);
        e->tree = tree;
        e->cat = cat;
        e->tmpl = tmpl;
        e->next = (*cache)->head;
        (*cache)->head = e;
    }
    return tmpl;
}
