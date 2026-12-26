#include "parser_state.h"

#include <stdlib.h>
#include <string.h>

#include "ast_priv.h"
#include "codes.h"
#include "lex_priv.h"
#include "lexer.h"
#include "strbuf.h"

/* f"..." is parsed as a typed AST block that builds a std/str.String and
   streams literal chunks and formatting calls into it. The block uses two
   compiler-private module aliases, injected as synthetic imports by p_file. */
#define FSTR_STR_ALIAS "$fstr_str"
#define FSTR_FMT_ALIAS "$fstr_fmt"
#define FSTR_META_ALIAS "$fstr_meta"
#define FSTR_BUF_ALIAS "$fstr_buf"

typedef struct FStrTokBuf { Token *v; size_t n, cap; } FStrTokBuf;

typedef struct FSpec {
    bool has_kind;
    int kind;          /* 0 Display, 1 Debug, 2 LowerHex, 3 UpperHex, 4 Binary, 5 Octal */
    bool has_width;
    uint64_t width;
    bool has_prec;
    uint64_t prec;
    bool has_align;
    char fill;
    char align;
    bool zero;
} FSpec;

typedef struct FPart {
    bool is_expr;
    Sym lit;
    size_t lit_len;
    const Token *toks;
    uint32_t ntoks;
    bool has_spec;
    FSpec spec;
} FPart;

typedef struct FStrInfo {
    const Node *block;
    FPart *parts;
    size_t nparts;
    struct FStrInfo *next;
} FStrInfo;

static void fb_init(FStrTokBuf *b) {
    memset(b, 0, sizeof *b);
}

static void fb_free(FStrTokBuf *b) {
    free(b->v);
    memset(b, 0, sizeof *b);
}

static Token *fb_add(FStrTokBuf *b, TokKind kind, const Token *at) {
    if (b->n == b->cap) {
        b->cap = b->cap ? b->cap * 2 : 64;
        b->v = xrealloc(b->v, b->cap * sizeof *b->v);
    }
    memset(&b->v[b->n], 0, sizeof b->v[b->n]);
    b->v[b->n].kind = (uint8_t)kind;
    b->v[b->n].file = at ? at->file : 0;
    b->v[b->n].lo = at ? at->lo : 0;
    b->v[b->n].hi = at ? at->hi : 0;
    return &b->v[b->n++];
}

static void fb_punct(FStrTokBuf *b, Punct p, const Token *at) {
    Token *t = fb_add(b, TK_PUNCT, at);

    t->id = (uint8_t)p;
}

static void fb_kw(FStrTokBuf *b, Kw k, const Token *at) {
    Token *t = fb_add(b, TK_KW, at);

    t->id = (uint8_t)k;
}

static void fb_ident_sym(FStrTokBuf *b, Sym s, const Token *at) {
    Token *t = fb_add(b, TK_IDENT, at);

    t->sym = s;
}

static void fb_ident(FStrTokBuf *b, Ast *ast, const char *s, const Token *at) {
    fb_ident_sym(b, intern(ast_interner(ast), s, strlen(s)), at);
}

static void fb_int(FStrTokBuf *b, Ast *ast, uint64_t v, const Token *at) {
    Token *t;
    char buf[32];

    snprintf(buf, sizeof buf, "%llu", (unsigned long long)v);
    t = fb_add(b, TK_INT, at);
    t->val = v;
    t->sym = intern(ast_interner(ast), buf, strlen(buf));
}

static void fb_char(FStrTokBuf *b, unsigned c, const Token *at) {
    Token *t = fb_add(b, TK_CHAR, at);

    t->val = c;
}

static void fb_bool(FStrTokBuf *b, bool v, const Token *at) {
    fb_kw(b, v ? KW_TRUE : KW_FALSE, at);
}

static void fb_path2(FStrTokBuf *b, Ast *ast, const char *a, const char *name, const Token *at) {
    fb_ident(b, ast, a, at);
    fb_punct(b, P_DOT, at);
    fb_ident(b, ast, name, at);
}

static void fb_path3(FStrTokBuf *b, Ast *ast, const char *a, const char *b2, const char *name,
                     const Token *at) {
    fb_path2(b, ast, a, b2, at);
    fb_punct(b, P_DOT, at);
    fb_ident(b, ast, name, at);
}

static bool is_align_char(char c) {
    return c == '<' || c == '^' || c == '>';
}

static int kind_code(char c) {
    switch (c) {
    case '?': return 1;
    case 'x': return 2;
    case 'X': return 3;
    case 'b': return 4;
    case 'o': return 5;
    default: return -1;
    }
}

static void parse_fspec(Parser *p, const Token *ft, const char *s, size_t n, FSpec *sp) {
    size_t i = 0;
    memset(sp, 0, sizeof *sp);
    sp->fill = ' ';
    sp->align = '>';
    if (n == 0)
        p_fail(p, E_114, ft, "empty format specifier in f-string");
    if (n == 1 && kind_code(s[0]) >= 0) {
        sp->has_kind = true;
        sp->kind = kind_code(s[0]);
        return;
    }
    if (is_align_char(s[i])) {
        sp->has_align = true;
        sp->fill = ' ';
        sp->align = s[i++];
    } else if (i + 1 < n && is_align_char(s[i + 1])) {
        sp->has_align = true;
        sp->fill = s[i];
        sp->align = s[i + 1];
        i += 2;
    }
    if (i < n && s[i] >= '0' && s[i] <= '9') {
        uint64_t w = 0;
        bool leading_zero = s[i] == '0' && i + 1 < n &&
                            s[i + 1] >= '0' && s[i + 1] <= '9';

        while (i < n && s[i] >= '0' && s[i] <= '9') {
            if (w > (uint64_t)1000000000)
                p_fail(p, E_114, ft, "format width is too large");
            w = w * 10 + (uint64_t)(s[i] - '0');
            i++;
        }
        sp->has_width = true;
        sp->width = w;
        if (leading_zero)
            sp->zero = true;
    }
    if (i < n && s[i] == '.') {
        uint64_t pr = 0;

        i++;
        if (i >= n || s[i] < '0' || s[i] > '9')
            p_fail(p, E_114, ft, "format precision needs digits");
        while (i < n && s[i] >= '0' && s[i] <= '9') {
            if (pr > (uint64_t)1000000000)
                p_fail(p, E_114, ft, "format precision is too large");
            pr = pr * 10 + (uint64_t)(s[i] - '0');
            i++;
        }
        sp->has_prec = true;
        sp->prec = pr;
    }
    if (i + 1 == n && kind_code(s[i]) >= 0) {
        sp->has_kind = true;
        sp->kind = kind_code(s[i]);
        i++;
    }
    if (i != n)
        p_fail(p, E_114, ft, "invalid format specifier in f-string");
}

static void emit_spec(FStrTokBuf *b, Ast *ast, const FSpec *sp, const Token *at) {
    static const char *const kinds[] = { "Display", "Debug", "LowerHex", "UpperHex", "Binary", "Octal" };

    if (sp->has_kind) {
        fb_path3(b, ast, FSTR_FMT_ALIAS, "FmtSpec", "of", at);
        fb_punct(b, P_LPAREN, at);
        fb_path3(b, ast, FSTR_FMT_ALIAS, "FmtKind", kinds[sp->kind], at);
        fb_punct(b, P_RPAREN, at);
    } else {
        fb_path3(b, ast, FSTR_FMT_ALIAS, "FmtSpec", "new", at);
        fb_punct(b, P_LPAREN, at);
        fb_punct(b, P_RPAREN, at);
    }
    if (sp->has_width) {
        fb_punct(b, P_DOT, at);
        fb_ident(b, ast, "with_width", at);
        fb_punct(b, P_LPAREN, at);
        fb_int(b, ast, sp->width, at);
        fb_punct(b, P_RPAREN, at);
    }
    if (sp->has_prec) {
        fb_punct(b, P_DOT, at);
        fb_ident(b, ast, "with_precision", at);
        fb_punct(b, P_LPAREN, at);
        fb_int(b, ast, sp->prec, at);
        fb_punct(b, P_RPAREN, at);
    }
    if (sp->has_align) {
        const char *an = sp->align == '<' ? "Left" : sp->align == '^' ? "Center" : "Right";

        fb_punct(b, P_DOT, at);
        fb_ident(b, ast, "with_fill", at);
        fb_punct(b, P_LPAREN, at);
        fb_char(b, (unsigned char)sp->fill, at);
        fb_punct(b, P_COMMA, at);
        fb_path3(b, ast, FSTR_FMT_ALIAS, "Align", an, at);
        fb_punct(b, P_RPAREN, at);
    }
    if (sp->zero) {
        fb_punct(b, P_DOT, at);
        fb_ident(b, ast, "with_flags", at);
        fb_punct(b, P_LPAREN, at);
        fb_bool(b, false, at);
        fb_punct(b, P_COMMA, at);
        fb_bool(b, false, at);
        fb_punct(b, P_COMMA, at);
        fb_bool(b, true, at);
        fb_punct(b, P_RPAREN, at);
    }
}

static void put_utf8(Sb *b, unsigned cp) {
    if (cp < 0x80) {
        sb_putc(b, (char)cp);
    } else if (cp < 0x800) {
        sb_putc(b, (char)(0xc0 | (cp >> 6)));
        sb_putc(b, (char)(0x80 | (cp & 0x3f)));
    } else if (cp < 0x10000) {
        sb_putc(b, (char)(0xe0 | (cp >> 12)));
        sb_putc(b, (char)(0x80 | ((cp >> 6) & 0x3f)));
        sb_putc(b, (char)(0x80 | (cp & 0x3f)));
    } else {
        sb_putc(b, (char)(0xf0 | (cp >> 18)));
        sb_putc(b, (char)(0x80 | ((cp >> 12) & 0x3f)));
        sb_putc(b, (char)(0x80 | ((cp >> 6) & 0x3f)));
        sb_putc(b, (char)(0x80 | (cp & 0x3f)));
    }
}

static int hexval(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static bool decode_escape(Parser *p, const Token *ft, const char *t, size_t end,
                          size_t *ip, Sb *sb) {
    size_t i = *ip + 1;
    char e;
    unsigned cp = 0;

    if (i >= end)
        p_fail(p, E_100, ft, "unterminated escape in f-string");
    e = t[i++];
    switch (e) {
    case 'n': cp = '\n'; break;
    case 't': cp = '\t'; break;
    case 'r': cp = '\r'; break;
    case '0': cp = 0; break;
    case '\\': cp = '\\'; break;
    case '"': cp = '"'; break;
    case '\'': cp = '\''; break;
    case 'x': {
        int hi, lo;

        if (i + 1 >= end || (hi = hexval((unsigned char)t[i])) < 0 ||
            (lo = hexval((unsigned char)t[i + 1])) < 0)
            p_fail(p, E_100, ft, "invalid \\x escape in f-string");
        sb_putc(sb, (char)(hi * 16 + lo));
        *ip = i + 2;
        return true;
    }
    case 'u': {
        size_t k = i;
        unsigned v = 0;
        size_t nd = 0;

        if (k >= end || t[k] != '{')
            p_fail(p, E_100, ft, "invalid \\u escape in f-string");
        k++;
        while (k < end && t[k] != '}') {
            int d = hexval((unsigned char)t[k]);

            if (d < 0 || v > 0x10ffff)
                p_fail(p, E_100, ft, "invalid \\u escape in f-string");
            v = v * 16 + (unsigned)d;
            nd++;
            k++;
        }
        if (nd == 0 || nd > 6 || k >= end || t[k] != '}' || v > 0x10ffff ||
            (v >= 0xd800 && v <= 0xdfff))
            p_fail(p, E_100, ft, "invalid \\u escape in f-string");
        put_utf8(sb, v);
        *ip = k + 1;
        return true;
    }
    default:
        p_fail(p, E_100, ft, "unknown escape in f-string");
    }
    put_utf8(sb, cp);
    *ip = i;
    return true;
}

/* Skip a quoted string or char literal while finding an interpolation's
   closing brace. */
static size_t skip_quoted(const char *t, size_t end, size_t i) {
    char q = t[i++];

    while (i < end) {
        if (t[i] == '\\') {
            i += (i + 1 < end) ? 2 : 1;
            continue;
        }
        if (t[i] == q) {
            i++;
            break;
        }
        i++;
    }
    return i;
}

static size_t skip_raw_quoted(const char *t, size_t end, size_t i) {
    size_t hashes = 0;

    i++;
    while (i < end && t[i] == '#') {
        hashes++;
        i++;
    }
    if (i >= end || t[i] != '"')
        return i;
    i++;
    while (i < end) {
        if (t[i] == '"') {
            size_t h = 0;

            while (i + 1 + h < end && t[i + 1 + h] == '#')
                h++;
            if (h == hashes)
                return i + 1 + hashes;
        }
        i++;
    }
    return i;
}

static size_t skip_nested_fstring(const char *t, size_t end, size_t i);

static size_t skip_expr_nested(const char *t, size_t end, size_t i) {
    int depth = 1;

    while (i < end && depth > 0) {
        char c = t[i];

        if (c == '"' || c == '\'') {
            i = skip_quoted(t, end, i);
            continue;
        }
        if (c == 'r' && i + 1 < end && (t[i + 1] == '"' || t[i + 1] == '#')) {
            i = skip_raw_quoted(t, end, i);
            continue;
        }
        if (c == 'f' && i + 1 < end && t[i + 1] == '"') {
            i = skip_nested_fstring(t, end, i);
            continue;
        }
        if (c == 'r' && i + 1 < end && t[i + 1] == 'f' && i + 2 < end &&
            t[i + 2] == '"') {
            i = skip_nested_fstring(t, end, i);
            continue;
        }
        if (c == '{') {
            depth++;
            i++;
            continue;
        }
        if (c == '}') {
            depth--;
            i++;
            continue;
        }
        i++;
    }
    return i;
}

static size_t skip_nested_fstring(const char *t, size_t end, size_t i) {
    bool raw = false;

    if (t[i] == 'r' || t[i] == 'f') {
        if (i + 1 < end && (t[i + 1] == 'f' || t[i + 1] == 'r')) {
            raw = true;
            i += 2;
        } else {
            i++;
        }
    }
    if (i >= end || t[i] != '"')
        return i;
    i++;
    while (i < end) {
        if (t[i] == '"') {
            return i + 1;
        }
        if (!raw && t[i] == '\\') {
            i += (i + 1 < end) ? 2 : 1;
            continue;
        }
        if (t[i] == '{') {
            if (i + 1 < end && t[i + 1] == '{') {
                i += 2;
                continue;
            }
            i = skip_expr_nested(t, end, i + 1);
            continue;
        }
        i++;
    }
    return i;
}

static void parts_push(FPart **parts, size_t *n, size_t *cap, const FPart *p) {
    if (*n == *cap) {
        *cap = *cap ? *cap * 2 : 8;
        *parts = xrealloc(*parts, *cap * sizeof **parts);
    }
    (*parts)[(*n)++] = *p;
}

static void add_lit(Parser *p, FPart **parts, size_t *pn, size_t *pc, Sb *text, size_t *cap_est) {
    Sym s;
    FPart part;

    memset(&part, 0, sizeof part);
    part.is_expr = false;
    part.lit_len = sb_len(text);
    s = intern(ast_interner(p->ast), sb_str(text), sb_len(text));
    part.lit = s;
    sb_free(text);
    *cap_est += part.lit_len + 4;
    parts_push(parts, pn, pc, &part);
}

bool p_has_fstring(Parser *p) {
    uint32_t i;

    if (!p || !p->t)
        return false;
    for (i = 0; i < p->n; i++)
        if (p->t[i].kind == TK_FSTRING)
            return true;
    return false;
}

const Node *p_fstring_import(Parser *p, const char *alias, const char *path) {
    const Token *t = p_peek(p);
    Node *imp = p_node(p, NK_IMPORT, t);
    Node *bp = p_node(p, NK_BARE_PATH, t);

    bp->name = intern(ast_interner(p->ast), path, strlen(path));
    bp->span.hi = t->hi;
    imp->name = intern(ast_interner(p->ast), alias, strlen(alias));
    imp->aux = IMP_INCLUDE;
    imp->a = bp;
    imp->span.hi = t->hi;
    return imp;
}

const Node *p_fstring(Parser *p) {
    const Token *ft = p_peek(p);
    size_t srclen = 0;
    const char *src = srcmap_text(ast_srcmap(p->ast), ft->file, &srclen);
    size_t body_start, body_end, i;
    bool raw = (ft->flags & TF_RAW) != 0;
    FPart *parts = NULL;
    size_t nparts = 0, cap_parts = 0, cap_est = 16;
    FStrTokBuf tb;
    Node *out = NULL;
    Node *err;

    p_enter(p);
    p_take(p);
    if (!src || ft->hi > srclen) {
        p_leave(p);
        p_fail(p, E_100, ft, "cannot read f-string source");
    }
    body_start = ft->lo;
    while (body_start < ft->hi && src[body_start] != '"')
        body_start++;
    if (body_start >= ft->hi || ft->hi == 0) {
        p_leave(p);
        p_fail(p, E_100, ft, "unterminated f-string");
    }
    body_start++;
    body_end = ft->hi - 1;
    i = body_start;
    while (i < body_end) {
        Sb text;

        sb_init(&text);
        while (i < body_end) {
            char c = src[i];

            if (c == '{') {
                if (i + 1 < body_end && src[i + 1] == '{') {
                    sb_putc(&text, '{');
                    i += 2;
                    continue;
                }
                break;
            }
            if (c == '}') {
                if (i + 1 < body_end && src[i + 1] == '}') {
                    sb_putc(&text, '}');
                    i += 2;
                    continue;
                }
                sb_free(&text);
                p_leave(p);
                p_fail(p, E_114, ft, "single '}' in f-string (use '}}')");
            }
            if (!raw && c == '\\') {
                (void)decode_escape(p, ft, src, body_end, &i, &text);
                continue;
            }
            if (raw && c == '\r') {
                sb_putc(&text, '\n');
                i++;
                if (i < body_end && src[i] == '\n')
                    i++;
                continue;
            }
            sb_putc(&text, c);
            i++;
        }
        if (sb_len(&text))
            add_lit(p, &parts, &nparts, &cap_parts, &text, &cap_est);
        else
            sb_free(&text);
        if (i >= body_end)
            break;
        /* interpolation */
        i++;
        {
            size_t start = i, j = i, colon = 0;
            int depth = 0;
            bool have_colon = false;
            FPart part;
            unsigned lnerr = 0;
            TokVec tv;

            while (j < body_end) {
                char c = src[j];

                if (c == '"' || c == '\'') {
                    j = skip_quoted(src, body_end, j);
                    continue;
                }
                if (c == 'r' && j + 1 < body_end && (src[j + 1] == '"' || src[j + 1] == '#')) {
                    j = skip_raw_quoted(src, body_end, j);
                    continue;
                }
                if (c == 'f' && j + 1 < body_end && src[j + 1] == '"') {
                    j = skip_nested_fstring(src, body_end, j);
                    continue;
                }
                if (c == 'r' && j + 1 < body_end && src[j + 1] == 'f' &&
                    j + 2 < body_end && src[j + 2] == '"') {
                    j = skip_nested_fstring(src, body_end, j);
                    continue;
                }
                if (c == '(' || c == '[' || c == '{') {
                    depth++;
                    j++;
                    continue;
                }
                if (c == ')' || c == ']') {
                    if (depth > 0)
                        depth--;
                    j++;
                    continue;
                }
                if (c == '}') {
                    if (depth == 0)
                        break;
                    depth--;
                    j++;
                    continue;
                }
                if (c == ':' && depth == 0 && !have_colon) {
                    colon = j;
                    have_colon = true;
                    j++;
                    continue;
                }
                j++;
            }
            if (j >= body_end) {
                sb_free(&text);
                p_leave(p);
                p_fail(p, E_114, ft, "unterminated interpolation in f-string");
            }
            {
                size_t expr_end = have_colon ? colon : j;

                if (expr_end <= start) {
                    p_leave(p);
                    p_fail(p, E_114, ft, "empty interpolation in f-string");
                }
                tv = lex_span(p->ast, ft->file, (uint32_t)start, (uint32_t)expr_end, &lnerr);
                if (lnerr || tv.n <= 1) {
                    p_leave(p);
                    p_fail(p, E_114, ft, "invalid expression in f-string interpolation");
                }
            }
            memset(&part, 0, sizeof part);
            part.is_expr = true;
            part.toks = tv.v;
            part.ntoks = tv.n - 1;
            if (have_colon) {
                part.has_spec = true;
                parse_fspec(p, ft, src + colon + 1, j - (colon + 1), &part.spec);
            }
            cap_est += 12;
            parts_push(&parts, &nparts, &cap_parts, &part);
            i = j + 1;
        }
    }

    fb_init(&tb);
    if (p->in_ct_fn) {
        /* Compile-time f-strings fold into meta.concat/meta.format, producing
           a str(static) with no runtime String allocation or formatting. */
        uint32_t nreal = 0;
        bool single_lit = true;

        p->need_fstr_meta = 1;
        for (size_t k = 0; k < nparts; k++) {
            if (parts[k].is_expr || parts[k].lit_len)
                nreal++;
            if (parts[k].is_expr || parts[k].lit_len == 0)
                single_lit = single_lit && !parts[k].is_expr;
        }
        if (nreal == 0) {
            Token *t = fb_add(&tb, TK_STRING, ft);

            t->sym = intern(ast_interner(p->ast), "", 0);
        } else if (single_lit) {
            for (size_t k = 0; k < nparts; k++)
                if (!parts[k].is_expr && parts[k].lit_len) {
                    Token *t = fb_add(&tb, TK_STRING, ft);

                    t->sym = parts[k].lit;
                    break;
                }
        } else {
            uint32_t emitted = 0;

            fb_path2(&tb, p->ast, FSTR_META_ALIAS, "concat", ft);
            fb_punct(&tb, P_LPAREN, ft);
            for (size_t k = 0; k < nparts; k++) {
                FPart *part = &parts[k];

                if (!part->is_expr && part->lit_len == 0)
                    continue;
                if (emitted++)
                    fb_punct(&tb, P_COMMA, ft);
                if (!part->is_expr) {
                    Token *t = fb_add(&tb, TK_STRING, ft);

                    t->sym = part->lit;
                    continue;
                }
                fb_path2(&tb, p->ast, FSTR_META_ALIAS, "format_fstring", ft);
                fb_punct(&tb, P_LPAREN, ft);
                for (uint32_t ti = 0; ti < part->ntoks; ti++) {
                    Token *t = fb_add(&tb, (TokKind)part->toks[ti].kind, ft);

                    *t = part->toks[ti];
                }
                fb_punct(&tb, P_COMMA, ft);
                fb_int(&tb, p->ast, part->has_spec && part->spec.has_kind ? (uint64_t)part->spec.kind : 0, ft);
                fb_punct(&tb, P_COMMA, ft);
                fb_int(&tb, p->ast, part->has_spec && part->spec.has_width ? part->spec.width : 0, ft);
                fb_punct(&tb, P_COMMA, ft);
                fb_bool(&tb, part->has_spec && part->spec.has_prec, ft);
                fb_punct(&tb, P_COMMA, ft);
                fb_int(&tb, p->ast, part->has_spec && part->spec.has_prec ? part->spec.prec : 0, ft);
                fb_punct(&tb, P_COMMA, ft);
                fb_char(&tb, part->has_spec ? (unsigned char)part->spec.fill : 32, ft);
                fb_punct(&tb, P_COMMA, ft);
                {
                    uint64_t ac = 3;

                    if (part->has_spec && part->spec.has_align)
                        ac = part->spec.align == '<' ? 0 : part->spec.align == '>' ? 1 : 2;
                    fb_int(&tb, p->ast, ac, ft);
                }
                fb_punct(&tb, P_COMMA, ft);
                fb_bool(&tb, part->has_spec && part->spec.zero, ft);
                fb_punct(&tb, P_RPAREN, ft);
            }
            fb_punct(&tb, P_RPAREN, ft);
        }
        {
            ParseOpts po = *p->opts;

            po.splices = p->splices != 0;
            po.dynamic = p->dynamic != 0;
            out = (Node *)parse_tokens(p->ast, tb.v, (uint32_t)tb.n, PC_EXPR, p->org, &po);
        }
        fb_free(&tb);
        free(parts);
        if (!out) {
            err = p_node(p, NK_ERROR, ft);
            err->span.hi = ft->hi;
            p_leave(p);
            return err;
        }
        p_leave(p);
        return out;
    }
    fb_punct(&tb, P_LBRACE, ft);
    fb_kw(&tb, KW_VAR, ft);
    fb_ident(&tb, p->ast, FSTR_BUF_ALIAS, ft);
    fb_punct(&tb, P_COLON, ft);
    fb_path2(&tb, p->ast, FSTR_STR_ALIAS, "String", ft);
    fb_punct(&tb, P_ASSIGN, ft);
    fb_path3(&tb, p->ast, FSTR_STR_ALIAS, "String", "with_capacity", ft);
    fb_punct(&tb, P_LPAREN, ft);
    fb_int(&tb, p->ast, (uint64_t)cap_est, ft);
    fb_punct(&tb, P_RPAREN, ft);
    fb_punct(&tb, P_SEMI, ft);
    for (size_t k = 0; k < nparts; k++) {
        FPart *part = &parts[k];

        if (!part->is_expr) {
            if (part->lit_len == 0)
                continue;
            fb_ident(&tb, p->ast, FSTR_BUF_ALIAS, ft);
            fb_punct(&tb, P_DOT, ft);
            fb_ident(&tb, p->ast, "push_str", ft);
            fb_punct(&tb, P_LPAREN, ft);
            {
                Token *t = fb_add(&tb, TK_STRING, ft);

                t->sym = part->lit;
            }
            fb_punct(&tb, P_RPAREN, ft);
            fb_punct(&tb, P_SEMI, ft);
            continue;
        }
        fb_kw(&tb, KW_CONST, ft);
        fb_add(&tb, TK_UNDERSCORE, ft);
        fb_punct(&tb, P_ASSIGN, ft);
        fb_path2(&tb, p->ast, FSTR_FMT_ALIAS, part->has_spec ? "write_with" : "write", ft);
        fb_punct(&tb, P_LPAREN, ft);
        fb_punct(&tb, P_CARET, ft);
        fb_ident(&tb, p->ast, FSTR_BUF_ALIAS, ft);
        fb_punct(&tb, P_COMMA, ft);
        fb_punct(&tb, P_AMP, ft);
        fb_punct(&tb, P_LPAREN, ft);
        for (uint32_t ti = 0; ti < part->ntoks; ti++) {
            Token *t = fb_add(&tb, (TokKind)part->toks[ti].kind, ft);

            *t = part->toks[ti];
        }
        fb_punct(&tb, P_RPAREN, ft);
        if (part->has_spec) {
            fb_punct(&tb, P_COMMA, ft);
            emit_spec(&tb, p->ast, &part->spec, ft);
        }
        fb_punct(&tb, P_RPAREN, ft);
        fb_punct(&tb, P_SEMI, ft);
    }
    fb_ident(&tb, p->ast, FSTR_BUF_ALIAS, ft);
    fb_punct(&tb, P_RBRACE, ft);
    {
        ParseOpts po = *p->opts;

        po.splices = p->splices != 0;
        po.dynamic = p->dynamic != 0;
        out = (Node *)parse_tokens(p->ast, tb.v, (uint32_t)tb.n, PC_EXPR, p->org, &po);
    }
    fb_free(&tb);
    if (!out) {
        free(parts);
        err = p_node(p, NK_ERROR, ft);
        err->span.hi = ft->hi;
        p_leave(p);
        return err;
    }
    {
        FStrInfo *fi = arena_alloc(p->tmp, sizeof *fi);

        fi->block = out;
        fi->nparts = nparts;
        fi->parts = nparts ? arena_alloc(p->tmp, nparts * sizeof *fi->parts) : NULL;
        if (nparts)
            memcpy(fi->parts, parts, nparts * sizeof *fi->parts);
        fi->next = (FStrInfo *)p->fstr_info;
        p->fstr_info = fi;
    }
    free(parts);
    p_leave(p);
    return out;
}

/* ---- zero-allocation sink optimization ---- */

typedef struct FStrSinkCtx {
    Parser *p;
    Sym io_aliases[16];
    uint32_t nio;
} FStrSinkCtx;

static bool sink_alias(FStrSinkCtx *cx, Sym s) {
    for (uint32_t i = 0; i < cx->nio; i++)
        if (cx->io_aliases[i] == s)
            return true;
    return false;
}

static FStrInfo *sink_info(Parser *p, const Node *block) {
    for (FStrInfo *fi = (FStrInfo *)p->fstr_info; fi; fi = fi->next)
        if (fi->block == block)
            return fi;
    return NULL;
}

static void sink_visit_node(FStrSinkCtx *cx, Node *n);

static void sink_child_cb(const Node *child, const char *slot, void *ud) {
    (void)slot;
    sink_visit_node((FStrSinkCtx *)ud, (Node *)child);
}

static bool sink_try_optimize(FStrSinkCtx *cx, Node *n) {
    Parser *p = cx->p;
    Node *callee, *base;
    const char *aname, *mname, *path;
    int is_err = -1, newline = 0;
    FStrInfo *fi;
    Node *arg;
    FStrTokBuf tb;
    Node *nb;

    if (n->kind != NK_CALL || !n->a || n->a->kind != NK_DOT || n->list.n != 1)
        return false;
    callee = (Node *)n->a;
    base = (Node *)callee->a;
    if (!base || base->kind != NK_IDENT)
        return false;
    if (!sink_alias(cx, base->name))
        return false;
    mname = node_text(p->ast, callee->name);
    if (strcmp(mname, "println") == 0) { is_err = 0; newline = 1; }
    else if (strcmp(mname, "print") == 0) { is_err = 0; newline = 0; }
    else if (strcmp(mname, "eprintln") == 0) { is_err = 1; newline = 1; }
    else if (strcmp(mname, "eprint") == 0) { is_err = 1; newline = 0; }
    else return false;
    arg = (Node *)n->list.v[0];
    if (!arg || arg->kind != NK_BLOCK)
        return false;
    fi = sink_info(p, arg);
    if (!fi)
        return false;
    (void)aname;
    (void)path;
    p->need_fstr_io = 1;
    fb_init(&tb);
    fb_punct(&tb, P_LBRACE, &(Token){ .file = n->span.file, .lo = n->span.lo, .hi = n->span.hi });
    {
        const Token *at = &(Token){ .file = n->span.file, .lo = n->span.lo, .hi = n->span.hi };

        fb_kw(&tb, KW_VAR, at);
        fb_ident(&tb, p->ast, "$fstr_p", at);
        fb_punct(&tb, P_COLON, at);
        fb_path2(&tb, p->ast, "$fstr_io", "Printer", at);
        fb_punct(&tb, P_ASSIGN, at);
        fb_path3(&tb, p->ast, "$fstr_io", "Printer", "begin", at);
        fb_punct(&tb, P_LPAREN, at);
        fb_bool(&tb, is_err != 0, at);
        fb_punct(&tb, P_RPAREN, at);
        fb_punct(&tb, P_SEMI, at);
        for (size_t k = 0; k < fi->nparts; k++) {
            FPart *part = &fi->parts[k];

            if (!part->is_expr) {
                if (!part->lit_len)
                    continue;
                fb_ident(&tb, p->ast, "$fstr_p", at);
                fb_punct(&tb, P_DOT, at);
                fb_ident(&tb, p->ast, "write_str", at);
                fb_punct(&tb, P_LPAREN, at);
                {
                    Token *t = fb_add(&tb, TK_STRING, at);

                    t->sym = part->lit;
                }
                fb_punct(&tb, P_RPAREN, at);
                fb_punct(&tb, P_SEMI, at);
                continue;
            }
            fb_ident(&tb, p->ast, "$fstr_p", at);
            fb_punct(&tb, P_DOT, at);
            fb_ident(&tb, p->ast, "arg_with", at);
            fb_punct(&tb, P_LPAREN, at);
            fb_punct(&tb, P_AMP, at);
            fb_punct(&tb, P_LPAREN, at);
            for (uint32_t ti = 0; ti < part->ntoks; ti++) {
                Token *t = fb_add(&tb, (TokKind)part->toks[ti].kind, at);

                *t = part->toks[ti];
            }
            fb_punct(&tb, P_RPAREN, at);
            fb_punct(&tb, P_COMMA, at);
            emit_spec(&tb, p->ast, &part->spec, at);
            fb_punct(&tb, P_RPAREN, at);
            fb_punct(&tb, P_SEMI, at);
        }
        fb_kw(&tb, KW_CONST, at);
        fb_add(&tb, TK_UNDERSCORE, at);
        fb_punct(&tb, P_ASSIGN, at);
        fb_ident(&tb, p->ast, "$fstr_p", at);
        fb_punct(&tb, P_DOT, at);
        fb_ident(&tb, p->ast, "end", at);
        fb_punct(&tb, P_LPAREN, at);
        fb_bool(&tb, newline != 0, at);
        fb_punct(&tb, P_RPAREN, at);
        fb_punct(&tb, P_SEMI, at);
    }
    fb_punct(&tb, P_RBRACE, &(Token){ .file = n->span.file, .lo = n->span.lo, .hi = n->span.hi });
    {
        ParseOpts po = *p->opts;
        uint32_t oid = n->id;
        Span osp = n->span;

        po.splices = p->splices != 0;
        po.dynamic = p->dynamic != 0;
        nb = (Node *)parse_tokens(p->ast, tb.v, (uint32_t)tb.n, PC_EXPR, p->org, &po);
        fb_free(&tb);
        if (!nb)
            return false;
        *n = *nb;
        n->id = oid;
        n->span = osp;
        return true;
    }
}

static void sink_visit_node(FStrSinkCtx *cx, Node *n) {
    if (!n || n->kind == NK_ERROR)
        return;
    if (sink_try_optimize(cx, n))
        return;
    ast_children(n, sink_child_cb, cx);
}

void p_fstring_sink_optimize(Parser *p, NodeBuf *items) {
    FStrSinkCtx cx;
    uint32_t i;

    if (!p || !items || !p->fstr_info)
        return;
    memset(&cx, 0, sizeof cx);
    cx.p = p;
    for (i = 0; i < items->n; i++) {
        const Node *it = items->v[i];

        if (!it || it->kind != NK_IMPORT || !it->name || !it->a)
            continue;
        if (it->a->kind != NK_BARE_PATH && it->a->kind != NK_STRING)
            continue;
        if (strcmp(node_text(p->ast, it->a->name), "std/io.craft") == 0 &&
            cx.nio < sizeof cx.io_aliases / sizeof cx.io_aliases[0])
            cx.io_aliases[cx.nio++] = it->name;
    }
    if (!cx.nio)
        return;
    for (i = 0; i < items->n; i++)
        if (items->v[i])
            sink_visit_node(&cx, (Node *)items->v[i]);
}
