#include "tools/fmt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/arena.h"
#include "base/diag.h"
#include "base/intern.h"
#include "base/srcmap.h"
#include "base/strbuf.h"
#include "syntax/ast.h"
#include "syntax/lexer.h"
#include "syntax/tok.h"

typedef struct {
    uint8_t kind;   /* 0 code, 1 line comment, 2 block comment */
    const char *p;
    size_t n;
    uint32_t nl;
    bool space;
    uint8_t tk, id; /* Token.kind / Punct or Kw id for code */
} Atom;

typedef struct {
    Atom *v;
    size_t n, cap;
} Atoms;

typedef struct {
    char open, close;
    bool block;
    bool multiline;
    bool allow_trail;
    bool has_item;
    bool last_comma;
    int base_indent;
} Ctx;

typedef struct {
    Sb out;
    int indent;
    bool line_start;
    int col;
    int sp;
    Ctx st[96];
    bool last_was_value;
    bool prev_prefix;
    bool line_block_kw;
    bool line_agg_kw;
    bool want_path;
    bool path_mode;
    bool at_start;
} Fmt;

static void atoms_push(Atoms *a, const Atom *at) {
    if (a->n == a->cap) {
        a->cap = a->cap ? a->cap * 2 : 64;
        a->v = xrealloc(a->v, a->cap * sizeof *a->v);
    }
    a->v[a->n++] = *at;
}

static void scan_gap(const char *src, size_t lo, size_t hi, Atoms *a,
                     uint32_t *out_nl, bool *out_space) {
    size_t i = lo;
    uint32_t nl = 0;
    bool sp = false;
    bool after_line = false;

    if (out_nl) *out_nl = 0;
    if (out_space) *out_space = false;

    while (i < hi) {
        char c = src[i];

        if (c == '\r') {
            i++;
            continue;
        }
        if (c == '\n') {
            if (after_line) {
                after_line = false;
            } else {
                nl++;
            }
            sp = false;
            i++;
            continue;
        }
        if (c == ' ' || c == '\t') {
            sp = true;
            i++;
            continue;
        }
        if (c == '/' && i + 1 < hi && src[i + 1] == '/') {
            Atom at;
            size_t s = i;

            i += 2;
            while (i < hi && src[i] != '\n' && src[i] != '\r')
                i++;
            memset(&at, 0, sizeof at);
            at.kind = 1;
            at.p = src + s;
            at.n = i - s;
            at.nl = nl;
            at.space = sp;
            atoms_push(a, &at);
            nl = 0;
            sp = false;
            after_line = true;
            continue;
        }
        if (c == '/' && i + 1 < hi && src[i + 1] == '*') {
            Atom at;
            size_t s = i;

            i += 2;
            while (i + 1 < hi && !(src[i] == '*' && src[i + 1] == '/')) {
                if (src[i] == '\n' && !after_line)
                    nl++;
                else if (src[i] == '\n')
                    after_line = false;
                i++;
            }
            if (i + 1 < hi)
                i += 2;
            else
                i = hi;
            memset(&at, 0, sizeof at);
            at.kind = 2;
            at.p = src + s;
            at.n = i - s;
            at.nl = nl;
            at.space = sp;
            atoms_push(a, &at);
            nl = 0;
            sp = false;
            after_line = false;
            continue;
        }
        /* Unknown gap byte (a BOM or a lexer-skipped fragment): keep it as
           a comment-like raw atom so nothing is ever dropped. */
        {
            Atom at;
            size_t s = i;

            while (i < hi && src[i] != '\n' && src[i] != '\r' &&
                   src[i] != ' ' && src[i] != '\t')
                i++;
            memset(&at, 0, sizeof at);
            at.kind = 2;
            at.p = src + s;
            at.n = i - s;
            at.nl = nl;
            at.space = sp;
            if (!(at.n == 3 && memcmp(at.p, "\xEF\xBB\xBF", 3) == 0))
                atoms_push(a, &at);
            nl = 0;
            sp = false;
        }
    }
    if (out_nl) *out_nl = nl;
    if (out_space) *out_space = sp;
}

static void build_atoms(const char *src, size_t len, Atoms *out) {
    Arena *arena = arena_new();
    Interner *in = intern_new();
    SrcMap *map = srcmap_new();
    Diags *diags;
    Ast *ast;
    FileId f;
    unsigned nerr = 0;
    TokVec tv;
    size_t prev = 0;
    uint32_t i;

    f = srcmap_add(map, "<fmt>", src, len);
    diags = diags_new(map);
    ast = ast_new(arena, in, map, diags);
    tv = lex_file(ast, f, &nerr);
    for (i = 0; i + 1 < tv.n; i++) {
        const Token *t = &tv.v[i];
        Atom at;

        if (t->kind == TK_EOF)
            break;
        memset(&at, 0, sizeof at);
        if (t->lo > prev)
            scan_gap(src, prev, t->lo, out, &at.nl, &at.space);
        at.kind = 0;
        at.p = src + t->lo;
        at.n = t->hi - t->lo;
        at.tk = t->kind;
        at.id = t->id;
        atoms_push(out, &at);
        prev = t->hi;
    }
    if (prev < len)
        scan_gap(src, prev, len, out, NULL, NULL);
    ast_free(ast);
    diags_free(diags);
    srcmap_free(map);
    intern_free(in);
    arena_free(arena);
}

static void trim_trailing(Fmt *f) {
    while (f->out.n > 0 && (f->out.p[f->out.n - 1] == ' ' || f->out.p[f->out.n - 1] == '\t'))
        f->out.p[--f->out.n] = '\0';
}

static void ensure_indent(Fmt *f) {
    if (!f->line_start)
        return;
    for (int i = 0; i < f->indent * 4; i++) {
        sb_putc(&f->out, ' ');
        f->col++;
    }
    f->line_start = false;
}

static void newline(Fmt *f) {
    trim_trailing(f);
    if (f->out.n == 0 || f->out.p[f->out.n - 1] != '\n')
        sb_putc(&f->out, '\n');
    f->line_start = true;
    f->col = 0;
    f->at_start = false;
}

static void blank_line(Fmt *f) {
    trim_trailing(f);
    if (f->out.n > 0 && f->out.p[f->out.n - 1] != '\n')
        sb_putc(&f->out, '\n');
    if (f->out.n > 0 && !(f->out.n >= 2 && f->out.p[f->out.n - 1] == '\n' &&
                          f->out.p[f->out.n - 2] == '\n'))
        sb_putc(&f->out, '\n');
    f->line_start = true;
    f->col = 0;
}

static void space(Fmt *f) {
    if (f->line_start || f->out.n == 0)
        return;
    if (f->out.p[f->out.n - 1] == ' ' || f->out.p[f->out.n - 1] == '\n')
        return;
    sb_putc(&f->out, ' ');
    f->col++;
}

static void raw_text(Fmt *f, const char *p, size_t n) {
    if (n == 0)
        return;
    ensure_indent(f);
    sb_putn(&f->out, p, n);
    for (size_t i = 0; i < n; i++) {
        if (p[i] == '\n') {
            f->line_start = true;
            f->col = 0;
        } else {
            f->col++;
        }
    }
    f->at_start = false;
}

static bool is_word_atom(const Atom *a) {
    if (a->kind != 0)
        return false;
    return a->tk == TK_IDENT || a->tk == TK_INT || a->tk == TK_FLOAT ||
           a->tk == TK_DURATION || a->tk == TK_CHAR || a->tk == TK_STRING ||
           a->tk == TK_KW || a->tk == TK_SPLICE || a->tk == TK_UNDERSCORE;
}

static bool text_eq(const Atom *a, const char *s) {
    size_t n = strlen(s);

    return a && a->kind == 0 && a->n == n && memcmp(a->p, s, n) == 0;
}

static bool atom_kw(const Atom *a, Kw k) {
    return a && a->kind == 0 && a->tk == TK_KW && a->id == (uint8_t)k;
}

static bool is_suffix_text(const Atom *a) {
    if (!a || a->kind != 0)
        return false;
    if (a->tk != TK_PUNCT)
        return false;
    switch ((Punct)a->id) {
    case P_COMMA: case P_RPAREN: case P_RBRACK: case P_RBRACE:
    case P_DOT: case P_DOTDOT: case P_DOTDOTEQ: case P_ELLIPSIS:
    case P_COLON: case P_QUESTION: case P_SEMI:
        return true;
    default:
        return false;
    }
}

static bool is_prefix_text(const Atom *a) {
    if (!a || a->kind != 0 || a->tk != TK_PUNCT)
        return false;
    switch ((Punct)a->id) {
    case P_DOT: case P_DOTDOT: case P_DOTDOTEQ: case P_ELLIPSIS:
        return true;
    case P_BANG: case P_AMP: case P_CARET: case P_STAR:
    case P_MINUS: case P_PLUS: case P_TILDE:
        return true;
    default:
        return false;
    }
}

static bool control_word_before_paren(const Atom *a) {
    if (!a || a->kind != 0 || a->tk != TK_KW)
        return false;
    switch ((Kw)a->id) {
    case KW_IF: case KW_WHILE: case KW_FOR: case KW_MATCH: case KW_WHEN:
    case KW_SCOPE: case KW_RETURN: case KW_START: case KW_SPAWN:
        return true;
    default:
        return false;
    }
}

static bool block_keyword(const Atom *a) {
    if (!a || a->kind != 0 || a->tk != TK_KW)
        return false;
    switch ((Kw)a->id) {
    case KW_FN: case KW_STRUCT: case KW_ENUM: case KW_UNION: case KW_IF:
    case KW_ELSE: case KW_WHILE: case KW_FOR: case KW_MATCH: case KW_WHEN:
    case KW_SCOPE: case KW_UNSAFE: case KW_TEST: case KW_QUOTE:
    case KW_DEFER: case KW_EXTERN:
        return true;
    default:
        return false;
    }
}

/* Requirement and satisfy are contextual words (ident tokens). */
static bool contextual_block_word(const Atom *a) {
    return text_eq(a, "requirement") || text_eq(a, "satisfy") ||
           text_eq(a, "theorem") || text_eq(a, "law") ||
           text_eq(a, "select") || text_eq(a, "scope");
}

static bool matching_close_after(const Atoms *at, size_t i, char open, char close,
                                 size_t *close_i) {
    int depth = 0;

    for (size_t j = i; j < at->n; j++) {
        const Atom *a = &at->v[j];

        if (a->kind != 0)
            continue;
        if (text_eq(a, (char[]){(char)open, 0}))
            depth++;
        else if (text_eq(a, (char[]){(char)close, 0})) {
            depth--;
            if (depth == 0) {
                *close_i = j;
                return true;
            }
        }
    }
    return false;
}

static bool literal_should_break(const Atoms *at, size_t i, char open, char close) {
    int depth = 0;
    size_t chars = 0;
    size_t j;

    for (j = i; j < at->n; j++) {
        const Atom *a = &at->v[j];

        if (a->kind != 0)
            continue;
        if (text_eq(a, (char[]){(char)open, 0}))
            depth++;
        else if (text_eq(a, (char[]){(char)close, 0})) {
            depth--;
            if (depth == 0)
                break;
        } else if (a->kind == 2 && memchr(a->p, '\n', a->n))
            return true;
        else if (a->kind != 0 && a->nl > 0 && j > i)
            return (a->nl >= 2) || a->kind == 1;
        if (j > i && a->kind == 0 && (a->tk == TK_IDENT || a->tk == TK_INT ||
                                      a->tk == TK_FLOAT || a->tk == TK_STRING ||
                                      a->tk == TK_KW))
            chars += a->n + 1;
        if (chars > 56)
            return true;
    }
    return false;
}

static size_t lookahead_len(const Atoms *at, size_t i, char close) {
    size_t n = 0;
    int depth = 0;

    for (size_t j = i + 1; j < at->n && j < i + 40; j++) {
        const Atom *a = &at->v[j];

        if (a->kind != 0) {
            if (a->nl > 0 || a->kind == 1)
                return 1000;
            continue;
        }
        if (text_eq(a, "(") || text_eq(a, "[") || text_eq(a, "{"))
            depth++;
        else if (text_eq(a, ")") || text_eq(a, "]") || text_eq(a, "}")) {
            if (depth == 0)
                break;
            depth--;
        } else if (depth == 0 && text_eq(a, (char[]){(char)(close), 0})) {
            break;
        }
        n += a->n + 1;
        if (n > 160)
            return n;
    }
    return n;
}

static void emit_comment(Fmt *f, const Atom *a, bool *after_block) {
    if (a->nl >= 2) {
        blank_line(f);
    } else if (a->nl >= 1) {
        if (!f->line_start)
            newline(f);
    } else if (f->at_start) {
        /* nothing */
    } else if (a->space || f->out.n > 0) {
        space(f);
    }
    if (a->kind == 1) {
        raw_text(f, a->p, a->n);
        newline(f);
    } else {
        const char *p = a->p, *end = a->p + a->n;

        while (p <= end) {
            const char *nlp = memchr(p, '\n', (size_t)(end - p));
            const char *q = nlp ? nlp : end;
            const char *s = p;

            while (s < q && (*s == ' ' || *s == '\t'))
                s++;
            if (s < q || p == a->p)
                raw_text(f, s, (size_t)(q - s));
            if (!nlp) {
                if (p == a->p && a->n == 0)
                    raw_text(f, p, 0);
                break;
            }
            newline(f);
            p = nlp + 1;
            if (p > end)
                break;
        }
        if (memchr(a->p, '\n', a->n)) {
            newline(f);
            *after_block = true;
        }
    }
    f->last_was_value = false;
    f->prev_prefix = false;
}

static bool pop_ctx(Fmt *f, char close, Ctx *c) {
    if (f->sp > 0 && f->st[f->sp - 1].close == close) {
        *c = f->st[--f->sp];
        return true;
    }
    return false;
}

static void push_ctx(Fmt *f, char open, char close, bool block, bool allow_trail,
                     bool multiline) {
    Ctx *c;

    if (f->sp >= (int)(sizeof f->st / sizeof f->st[0]))
        return;
    c = &f->st[f->sp++];
    memset(c, 0, sizeof *c);
    c->open = open;
    c->close = close;
    c->block = block;
    c->allow_trail = allow_trail;
    c->multiline = multiline;
    c->base_indent = f->indent;
    (void)multiline;
}

char *craft_fmt_source(const char *path, const char *src, size_t len,
                       size_t *out_len, char **err) {
    Atoms atoms = { 0 };
    Fmt f;
    size_t i;
    bool after_block_comment = false;

    (void)path;
    if (err)
        *err = NULL;
    build_atoms(src, len, &atoms);
    memset(&f, 0, sizeof f);
    sb_init(&f.out);
    f.line_start = true;
    f.at_start = true;

    for (i = 0; i < atoms.n; i++) {
        const Atom *a = &atoms.v[i];
        const Atom *prev = NULL;

        if (a->kind != 0) {
            emit_comment(&f, a, &after_block_comment);
            continue;
        }
        if ((a->nl >= 2 || (a->nl >= 1 && i > 0 && atoms.v[i - 1].kind == 1)) &&
            !f.at_start)
            blank_line(&f);
        if (after_block_comment) {
            if (!f.line_start)
                newline(&f);
            after_block_comment = false;
        }
        for (size_t k = i; k > 0; k--) {
            if (atoms.v[k - 1].kind == 0) {
                prev = &atoms.v[k - 1];
                break;
            }
        }

        /* Bare include paths are one lexical path in the grammar:
           std/io.craft and std/meta.craft are written without spaces. */
        if (f.path_mode) {
            if (text_eq(a, ")")) {
                raw_text(&f, a->p, a->n);
                f.path_mode = false;
                f.last_was_value = true;
                f.prev_prefix = false;
                continue;
            }
            raw_text(&f, a->p, a->n);
            f.last_was_value = true;
            f.prev_prefix = false;
            continue;
        }
        if (f.want_path && text_eq(a, "(")) {
            raw_text(&f, a->p, a->n);
            f.want_path = false;
            f.path_mode = true;
            f.last_was_value = false;
            f.prev_prefix = false;
            continue;
        }
        if (f.want_path)
            f.want_path = false;

        /* Closing delimiters. */
        if (text_eq(a, "}") || text_eq(a, ")") || text_eq(a, "]")) {
            Ctx c;
            bool block = a->p[0] == '}' && pop_ctx(&f, '}', &c) && c.block;
            if (a->p[0] != '}')
                pop_ctx(&f, a->p[0], &c);
            if (block) {
                if (c.multiline && c.allow_trail && c.has_item && !c.last_comma) {
                    trim_trailing(&f);
                    ensure_indent(&f);
                    sb_putc(&f.out, ',');
                    f.col++;
                }
                if (!f.line_start)
                    newline(&f);
                f.indent = c.base_indent;
                raw_text(&f, a->p, a->n);
                f.last_was_value = true;
                f.prev_prefix = false;
                f.line_block_kw = false;
                /* A block close ends the current header; a following else
                   stays on the same line. */
                if (i + 1 < atoms.n && atoms.v[i + 1].kind == 0 &&
                    !text_eq(&atoms.v[i + 1], "else") &&
                    !text_eq(&atoms.v[i + 1], ",") &&
                    !text_eq(&atoms.v[i + 1], ";") &&
                    !text_eq(&atoms.v[i + 1], ")") &&
                    !text_eq(&atoms.v[i + 1], "]") &&
                    !text_eq(&atoms.v[i + 1], ".") &&
                    !text_eq(&atoms.v[i + 1], "?"))
                    newline(&f);
                continue;
            }
            if (c.multiline) {
                if (c.allow_trail && c.has_item && !c.last_comma) {
                    trim_trailing(&f);
                    ensure_indent(&f);
                    sb_putc(&f.out, ',');
                    f.col++;
                }
                if (!f.line_start)
                    newline(&f);
                f.indent = c.base_indent;
            } else if (c.block && !c.multiline) {
                space(&f);
            } else if (a->p[0] == '}' && !c.block && c.has_item) {
                space(&f);
            }
            raw_text(&f, a->p, a->n);
            f.last_was_value = true;
            f.prev_prefix = false;
                if (f.sp > 0 && !text_eq(a, "}")) {
                Ctx *p = &f.st[f.sp - 1];

                p->last_comma = false;
                if (p->allow_trail)
                    p->has_item = true;
            }
            continue;
        }

        /* Braces opening a block or an aggregate literal. */
        if (text_eq(a, "{")) {
            bool is_block = f.line_block_kw || block_keyword(prev) ||
                            (prev && text_eq(prev, "=>")) ||
                            (prev && text_eq(prev, ")"));
            bool multiline;
            size_t close_i = 0;

            if (is_block) {
                if (!f.line_start)
                    space(&f);
                raw_text(&f, a->p, a->n);
                if (i + 1 < atoms.n && atoms.v[i + 1].kind == 0 &&
                    text_eq(&atoms.v[i + 1], "}")) {
                    push_ctx(&f, '{', '}', true, false, false);
                    space(&f);
                    f.line_block_kw = false;
                    f.last_was_value = false;
                    f.prev_prefix = false;
                    continue;
                }
                push_ctx(&f, '{', '}', true, f.line_agg_kw, true);
                f.indent++;
                newline(&f);
                f.line_block_kw = false;
                f.line_agg_kw = false;
                f.last_was_value = false;
                f.prev_prefix = false;
                continue;
            }
            if (!f.line_start)
                space(&f);
            raw_text(&f, a->p, a->n);
            multiline = literal_should_break(&atoms, i, '{', '}');
            if (matching_close_after(&atoms, i, '{', '}', &close_i) &&
                close_i == i + 1)
                multiline = false;
            push_ctx(&f, '{', '}', false, true, multiline);
            if (multiline) {
                f.indent++;
                newline(&f);
            } else {
                space(&f);
            }
            f.last_was_value = false;
            f.prev_prefix = false;
            continue;
        }

        if (text_eq(a, "(") || text_eq(a, "[")) {
            bool is_paren = a->p[0] == '(';
            bool allow;
            bool ctrl = control_word_before_paren(prev);
            bool prev_value = prev && is_word_atom(prev) && !atom_kw(prev, KW_IF) &&
                              !atom_kw(prev, KW_WHILE) && !atom_kw(prev, KW_FOR) &&
                              !atom_kw(prev, KW_MATCH) && !atom_kw(prev, KW_WHEN) &&
                              !atom_kw(prev, KW_SCOPE) && !atom_kw(prev, KW_RETURN);

            if (!prev || text_eq(prev, "(") || text_eq(prev, "[") || text_eq(prev, "{") ||
                ctrl || text_eq(prev, ",") || text_eq(prev, "=") ||
                is_prefix_text(prev))
                allow = false;
            else
                allow = is_paren && (prev_value || text_eq(prev, ")") || text_eq(prev, "]") ||
                                     text_eq(prev, "}"));

            if (ctrl && !f.line_start)
                space(&f);
            raw_text(&f, a->p, a->n);
            push_ctx(&f, a->p[0], a->p[0] == '(' ? ')' : ']', false,
                     is_paren ? allow : false, false);
            f.last_was_value = false;
            f.prev_prefix = false;
            continue;
        }

        if (text_eq(a, ",")) {
            Ctx *c = f.sp > 0 ? &f.st[f.sp - 1] : NULL;

            trim_trailing(&f);
            ensure_indent(&f);
            raw_text(&f, a->p, a->n);
            if (c) {
                c->has_item = true;
                c->last_comma = true;
            }
            if (c && (c->multiline ||
                      (c->allow_trail && f.col + (int)lookahead_len(&atoms, i, c->close) > 100))) {
                if (!c->multiline) {
                    c->multiline = true;
                    f.indent = c->base_indent + 1;
                }
                newline(&f);
            } else {
                space(&f);
            }
            f.last_was_value = false;
            f.prev_prefix = false;
            continue;
        }

        if (text_eq(a, ";")) {
            trim_trailing(&f);
            raw_text(&f, a->p, a->n);
            if (f.sp > 0 && f.st[f.sp - 1].open == '(') {
                space(&f);
            } else {
                newline(&f);
            }
            f.last_was_value = false;
            f.prev_prefix = false;
            f.line_block_kw = false;
            continue;
        }

        if (text_eq(a, ":")) {
            trim_trailing(&f);
            raw_text(&f, a->p, a->n);
            /* `::` does not occur in Craft; a colon is followed by a space
               unless it is the end of a label/pattern handled by newline
               context. */
            f.last_was_value = false;
            f.prev_prefix = false;
            continue;
        }

        /* Prefix unary operators attach to their operand. */
        {
            bool prefix = false;

            if (a->tk == TK_PUNCT) {
                switch ((Punct)a->id) {
                case P_MINUS: case P_PLUS: case P_STAR: case P_AMP:
                case P_CARET: case P_TILDE: case P_BANG:
                    prefix = !f.last_was_value;
                    break;
                default:
                    break;
                }
            }

            if (prefix) {
                if (!f.line_start && !f.prev_prefix && !text_eq(prev, "(") &&
                    !text_eq(prev, "[") && !text_eq(prev, "{") &&
                    !(prev && prev->tk == TK_PUNCT &&
                      (prev->id == (uint8_t)P_DOT || prev->id == (uint8_t)P_DOTDOT)))
                    space(&f);
                raw_text(&f, a->p, a->n);
                f.last_was_value = false;
                f.prev_prefix = true;
                continue;
            }
        }

        /* Normal spacing between tokens. */
        {
            bool no_before = false;

            if (is_suffix_text(a))
                no_before = true;
            if (f.prev_prefix)
                no_before = true;
            if (prev && text_eq(prev, "(") )
                no_before = true;
            if (prev && text_eq(prev, "["))
                no_before = true;
            if (prev && text_eq(prev, "."))
                no_before = true;
            if (prev && (text_eq(prev, "..") || text_eq(prev, "..=") ||
                         text_eq(prev, "...")))
                no_before = true;
            if (prev && text_eq(prev, ":"))
                no_before = false;
            if (prev && text_eq(prev, "{") && !f.line_start)
                no_before = true;
            if (!no_before)
                space(&f);
            raw_text(&f, a->p, a->n);
            if (text_eq(a, ":"))
                f.last_was_value = false;
            else if (text_eq(a, "?") || text_eq(a, ")") || text_eq(a, "]") ||
                     text_eq(a, "}") || is_word_atom(a))
                f.last_was_value = true;
            else if (a->tk == TK_PUNCT &&
                     (a->id == (uint8_t)P_DOT || a->id == (uint8_t)P_DOTDOT ||
                      a->id == (uint8_t)P_DOTDOTEQ || a->id == (uint8_t)P_ELLIPSIS))
                f.last_was_value = false;
            else if (a->tk == TK_PUNCT)
                f.last_was_value = false;
            f.prev_prefix = false;
            if (block_keyword(a) || contextual_block_word(a))
                f.line_block_kw = true;
            if (text_eq(a, "include") || text_eq(a, "cinclude"))
                f.want_path = true;
            if (atom_kw(a, KW_STRUCT) || atom_kw(a, KW_ENUM) || atom_kw(a, KW_UNION))
                f.line_agg_kw = true;
            if (f.sp > 0 && !text_eq(a, ",")) {
                Ctx *c = &f.st[f.sp - 1];

                c->last_comma = false;
                if (c->allow_trail && !text_eq(a, "(") && !text_eq(a, "["))
                    c->has_item = true;
            }
        }
    }

    trim_trailing(&f);
    while (f.out.n > 0 && f.out.p[f.out.n - 1] == '\n')
        f.out.p[--f.out.n] = '\0';
    if (f.out.n > 0)
        sb_putc(&f.out, '\n');
    if (out_len)
        *out_len = f.out.n;
    free(atoms.v);
    return f.out.p;
}
