#include "parser_state.h"

#include <string.h>

#include "ast_priv.h"
#include "codes.h"
#include "strbuf.h"

static bool word_is(Parser *p, const char *w) {
    const Token *t = p_peek(p);

    return t->kind == TK_IDENT && strcmp(node_text(p->ast, t->sym), w) == 0;
}

static bool path_seg_tok(const Token *t) {
    return t->kind == TK_IDENT || t->kind == TK_KW;
}

static const char *path_seg_text(Parser *p, const Token *t) {
    return t->kind == TK_KW ? kw_name((Kw)t->id) : node_text(p->ast, t->sym);
}

static bool rel_prefix_ahead(Parser *p) {
    const Token *t = p_peek(p);
    const Token *slash = p_peekn(p, 1);

    return (t->kind == TK_PUNCT && (t->id == P_DOT || t->id == P_DOTDOT)) &&
           slash->kind == TK_PUNCT && slash->id == P_SLASH;
}

/* A quoteless relative path such as `./foo/bar.craft` or
   `../foo/bar.craft`. It names the same search order as a quoted path: the
   including file's directory first. Leading `./` segments are normalized
   away and leading `../` segments are kept. */
static const Node *relative_path(Parser *p) {
    const Token *t = p_peek(p);
    Node *n;
    Sb buf;

    sb_init(&buf);
    while (rel_prefix_ahead(p)) {
        if (p_peek(p)->id == P_DOTDOT)
            sb_puts(&buf, "../");
        p_take(p);                       /* `.` or `..` */
        p_take(p);                       /* `/` */
    }
    if (!(p_peek(p)->kind == TK_IDENT ||
          (p_peek(p)->kind == TK_KW &&
           p_peekn(p, 1)->kind == TK_PUNCT &&
           (p_peekn(p, 1)->id == P_SLASH || p_peekn(p, 1)->id == P_DOT ||
            p_peekn(p, 1)->id == P_MINUS)))) {
        sb_free(&buf);
        p_unexpected(p, "a path after './' or '../'");
    }
    for (;;) {
        const Token *id = p_take(p);

        sb_puts(&buf, path_seg_text(p, id));
        if (!(p_at(p, P_SLASH) || p_at(p, P_DOT) || p_at(p, P_MINUS)) ||
            !path_seg_tok(p_peekn(p, 1)))
            break;
        {
            const Token *sep = p_take(p);

            sb_putc(&buf, sep->id == P_SLASH ? '/' : sep->id == P_DOT ? '.' : '-');
        }
    }
    n = p_node(p, NK_STRING, t);
    n->name = intern(ast_interner(p->ast), sb_str(&buf), sb_len(&buf));
    sb_free(&buf);
    return p_end(p, n);
}

static const Node *import_path(Parser *p) {
    const Token *t = p_peek(p);

    if (t->kind == TK_STRING) {
        Node *n = p_node(p, NK_STRING, t);

        n->name = p_take(p)->sym;
        return p_end(p, n);
    }
    if (rel_prefix_ahead(p))
        return relative_path(p);
    if (t->kind == TK_IDENT ||
        (t->kind == TK_KW &&
         (p_peekn(p, 1)->kind == TK_PUNCT &&
          (p_peekn(p, 1)->id == P_SLASH || p_peekn(p, 1)->id == P_DOT ||
           p_peekn(p, 1)->id == P_MINUS)))) {
        Sb buf;
        Node *n;

        sb_init(&buf);
        for (;;) {
            const Token *id = p_take(p);
            const Token *sep;

            sb_puts(&buf, path_seg_text(p, id));
            if (!(p_at(p, P_SLASH) || p_at(p, P_DOT) || p_at(p, P_MINUS)) ||
                !path_seg_tok(p_peekn(p, 1)))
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
