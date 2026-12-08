#include "parser_state.h"

#include <string.h>

#include "ast_priv.h"
#include "codes.h"
#include "strbuf.h"

static bool word_is(Parser *p, const char *w) {
    const Token *t = p_peek(p);

    return t->kind == TK_IDENT && strcmp(node_text(p->ast, t->sym), w) == 0;
}

static const Node *import_path(Parser *p) {
    const Token *t = p_peek(p);

    if (t->kind == TK_STRING) {
        Node *n = p_node(p, NK_STRING, t);

        n->name = p_take(p)->sym;
        return p_end(p, n);
    }
    if (t->kind == TK_IDENT) {
        Sb buf;
        Node *n;

        sb_init(&buf);
        for (;;) {
            const Token *id = p_take(p);
            const Token *sep;

            sb_puts(&buf, node_text(p->ast, id->sym));
            if (!(p_at(p, P_SLASH) || p_at(p, P_DOT) || p_at(p, P_MINUS)) ||
                p_peekn(p, 1)->kind != TK_IDENT)
                break;
            sep = p_take(p);
            sb_putc(&buf, sep->id == P_SLASH ? '/' : sep->id == P_DOT ? '.' : '-');
        }
        n = p_node(p, NK_BARE_PATH, t);
        n->name = intern(ast_interner(p->ast), sb_str(&buf), sb_len(&buf));
        sb_free(&buf);
        return p_end(p, n);
    }
    return p_expr(p);
}

static const Node *import_item(Parser *p, Sym alias) {
    const Token *t = p_peek(p);
    Node *n = p_node(p, NK_IMPORT, t);

    n->name = alias;
    if (word_is(p, "cinclude"))
        n->aux = IMP_CINCLUDE;
    else
        n->aux = IMP_INCLUDE;
    p_take(p);
    p_expect(p, P_LPAREN);
    n->a = import_path(p);
    p_expect(p, P_RPAREN);
    p_expect(p, P_SEMI);
    return p_end(p, n);
}

const Node *p_import(Parser *p) {
    Sym alias = 0;

    if (p_at_kw(p, KW_USE)) {
        p_take(p);
        if (p_peek(p)->kind != TK_IDENT)
            p_unexpected(p, "an import alias");
        alias = p_ident(p);
        p_expect(p, P_ASSIGN);
    }
    if (!word_is(p, "include") && !word_is(p, "cinclude"))
        p_unexpected(p, "include or cinclude");
    return import_item(p, alias);
}

bool p_import_ahead(Parser *p) {
    return word_is(p, "include") || word_is(p, "cinclude") ||
           (p_at_kw(p, KW_USE) && p_peekn(p, 1)->kind == TK_IDENT &&
            p_peekn(p, 2)->kind == TK_PUNCT && p_peekn(p, 2)->id == P_ASSIGN);
}
