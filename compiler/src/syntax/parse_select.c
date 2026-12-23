#include "parser_state.h"

#include <string.h>
#include "ast_priv.h"
#include "codes.h"

static bool word_is(Parser *p, Sym word) {
    return p_at_word(p, word);
}

static const Node *select_arm(Parser *p) {
    const Token *t = p_peek(p);
    Node *n = p_node(p, NK_SELECT_ARM, t);

    if (p_peek(p)->kind == TK_IDENT && p_peekn(p, 1)->kind == TK_PUNCT &&
        p_peekn(p, 1)->id == P_ASSIGN) {
        n->a = p_pattern(p);
        p_take(p);
    }
    if (p_peek(p)->kind == TK_UNDERSCORE &&
        p_peekn(p, 1)->kind == TK_PUNCT && p_peekn(p, 1)->id == P_FATARROW) {
        p_take(p);
        n->aux = SEL_DEFAULT;
        p_expect(p, P_FATARROW);
        n->c = p_block(p);
        return p_end(p, n);
    }
    if (word_is(p, ast_words(p->ast)->timeout)) {
        p_take(p);
        n->aux = SEL_TIMEOUT;
        p_expect(p, P_LPAREN);
        n->b = p_expr(p);
        p_expect(p, P_RPAREN);
    } else if (word_is(p, ast_words(p->ast)->cancelled)) {
        p_take(p);
        n->aux = SEL_CANCELLED;
    } else {
        n->aux = SEL_OP;
        n->b = p_postfix(p);
    }
    p_expect(p, P_FATARROW);
    n->c = p_block(p);
    return p_end(p, n);
}

const Node *p_select(Parser *p) {
    const Token *t = p_take(p);
    Node *n = p_node(p, NK_SELECT, t);
    NodeBuf arms = { 0 };
    bool closed = false;

    /* Optional contextual `biased` modifier: `select biased {... }` */
    if (p_peek(p)->kind == TK_IDENT) {
        const char *w = intern_str(p->ast->in, p_peek(p)->sym, NULL);
        if (w && strcmp(w, "biased") == 0) {
            p_take(p);
            n->aux = 1;
        }
    }
    p_expect(p, P_LBRACE);
    while (!p_at(p, P_RBRACE) && p_peek(p)->kind != TK_EOF) {
        Recover r;

        p_rec_push(p, &r, SYNC_LIST, UINT32_MAX);
        if (setjmp(r.jb) == 0) {
            p_buf_push(p, &arms, select_arm(p));
            p_rec_pop(p, &r);
        } else {
            (void)p_recover(p, &r);
            while (p_peek(p)->kind != TK_EOF) {
                if (p_at(p, P_RBRACE)) {
                    p_take(p);
                    closed = true;
                    break;
                }
                if (p_at(p, P_LBRACE)) {
                    uint32_t close = p->close ? p->close[p->i] : UINT32_MAX;

                    p->i = close == UINT32_MAX ? p->n - 1 : close + 1;
                    continue;
                }
                p_take(p);
            }
            break;
        }
    }
    if (!closed)
        p_expect(p, P_RBRACE);
    n->list = p_freeze(p, &arms);
    return p_end(p, n);
}
