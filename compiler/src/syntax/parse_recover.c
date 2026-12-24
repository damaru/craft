#include "parser_state.h"

void p_rec_push(Parser *p, Recover *r, SyncSet s, uint32_t close) {
    r->up = p->rec;
    r->set = s;
    r->close = close;
    r->depth = p->depth;
    r->nostruct = p->nostruct;
    r->guard = p->guard;
    r->allow_assign = p->allow_assign;
    r->no_or_type = p->no_or_type;
    r->in_req = p->in_req;
    r->item_unsafe = p->item_unsafe;
    r->in_extern = p->in_extern;
    r->item_block = p->item_block;
    p->rec = r;
}

/* Also restores the state p_fail's longjmp skipped (SY-H7). On the normal
   path the values are already the saved ones, so this is a no-op there. */
void p_rec_pop(Parser *p, Recover *r) {
    if (p->rec != r)
        return;
    p->rec = r->up;
    p->depth = r->depth;
    p->nostruct = r->nostruct;
    p->guard = r->guard;
    p->allow_assign = r->allow_assign;
    p->no_or_type = r->no_or_type;
    p->in_req = r->in_req;
    p->item_unsafe = r->item_unsafe;
    p->in_extern = r->in_extern;
    p->item_block = r->item_block;
}

static bool stmt_start(Parser *p) {
    if (p_peek(p)->kind != TK_KW)
        return false;
    switch ((Kw)p_peek(p)->id) {
    case KW_IF: case KW_WHILE: case KW_FOR: case KW_MATCH: case KW_RETURN:
    case KW_BREAK: case KW_CONTINUE: case KW_GOTO: case KW_DEFER: case KW_SCOPE:
    case KW_SPAWN: case KW_QUOTE: case KW_WHEN: case KW_UNSAFE: case KW_START:
    case KW_CONST: case KW_VAR: case KW_PUB: case KW_FN: case KW_STRUCT:
    case KW_ENUM: case KW_UNION: case KW_TYPE: case KW_TEST:
        return true;
    default:
        return false;
    }
}

static bool item_start(Parser *p) {
    if (p_peek(p)->kind == TK_KW)
        switch ((Kw)p_peek(p)->id) {
        case KW_PUB: case KW_FN: case KW_STRUCT: case KW_ENUM: case KW_UNION:
        case KW_TYPE: case KW_USE: case KW_CONST: case KW_VAR: case KW_EXTERN:
        case KW_STATIC: case KW_UNSAFE: case KW_TEST: case KW_WHEN: case KW_QUOTE:
            return true;
        default:
            break;
        }
    return p_at_word(p, ast_words(p->ast)->protocol) ||
           p_at_word(p, ast_words(p->ast)->implement) ||
           p_at_word(p, ast_words(p->ast)->theorem);
}

static bool sync_here(Parser *p, SyncSet s, uint32_t close) {
    const Token *t = p_peek(p);

    if (t->kind == TK_EOF)
        return true;
    switch (s) {
    case SYNC_ITEM:
        return item_start(p);
    case SYNC_STMT:
        if (t->kind == TK_PUNCT && t->id == P_SEMI)
            return true;
        if (t->kind == TK_PUNCT && t->id == P_RBRACE)
            return close == UINT32_MAX || p->i == close;
        return stmt_start(p);
    case SYNC_LIST:
        return t->kind == TK_PUNCT &&
               (t->id == P_COMMA || t->id == P_RPAREN || t->id == P_RBRACK ||
                t->id == P_RBRACE || t->id == P_SEMI);
    }
    return true;
}

static bool skip_group(Parser *p, uint32_t bound) {
    uint32_t c;

    if (p_peek(p)->kind != TK_PUNCT || !p->close)
        return false;
    c = p->close[p->i];
    if (c == UINT32_MAX || c <= p->i)
        return false;
    if (bound != UINT32_MAX && c >= bound)
        return false;
    p->i = c + 1;
    p->consumed = 1;
    return true;
}

const Node *p_recover(Parser *p, Recover *r) {
    uint32_t start = p->i;
    uint32_t lo = p_peek(p)->lo;
    Node *err;

    p_rec_pop(p, r);
    while (p->i < p->n) {
        if (r->close != UINT32_MAX && p->i >= r->close)
            break;
        if (sync_here(p, r->set, r->close))
            break;
        if (skip_group(p, r->close))
            continue;
        p_take(p);
        p->consumed = 1;
    }
    err = p_node_at(p, NK_ERROR, lo);
    err->span.hi = p->i > start ? p_prev(p)->hi : lo;
    p->consumed = 0;
    return err;
}
