#include "meta_str.h"

#include <stdio.h>
#include <string.h>

#include "base/intern.h"
#include "ct/hyg.h"
#include "ct_int.h"
#include "sema/sema.h"
#include "token_int.h"

/* One step per call plus one per started 64-byte block of the string built or
 * read (spec/lib/meta.md §5.7, "Fuel"). */
static int bill(CtCtx *cx, size_t n, Pos at) {
    uint64_t cost = 1 + (uint64_t)(n / 64) + (n % 64 ? 1 : 0);

    while (cost--)
        if (ct_step(cx, at))
            return 1;
    return 0;
}

static uint64_t mask_of(int bits) {
    if (bits <= 0 || bits >= 64)
        return ~(uint64_t)0;
    return ((uint64_t)1 << bits) - 1;
}

static uint64_t norm_u(const CtVal *v) {
    return (uint64_t)v->as.i & mask_of(v->bits);
}

static int64_t norm_s(const CtVal *v) {
    uint64_t u = norm_u(v);

    if (v->bits > 0 && v->bits < 64 && (u & ((uint64_t)1 << (v->bits - 1))))
        u |= ~mask_of(v->bits);
    return (int64_t)u;
}

static CtVal *mk_str(CtCtx *cx, const char *p, size_t n) {
    CtVal *v = ctv_new(cx, CV_STR);

    v->as.s.p = p;
    v->as.s.n = n;
    return v;
}

static CtVal *copy_str(CtCtx *cx, const char *p, size_t n) {
    char *b = arena_alloc(cx->sema->arena, n + 1);

    if (n)
        memcpy(b, p, n);
    b[n] = 0;
    return mk_str(cx, b, n);
}

static size_t fmt_dec(const CtVal *v, char *buf, size_t cap) {
    int n;

    if (v->sgn)
        n = snprintf(buf, cap, "%lld", (long long)norm_s(v));
    else
        n = snprintf(buf, cap, "%llu", (unsigned long long)norm_u(v));
    return n < 0 ? 0 : (size_t)n;
}

/* Lowercase hexadecimal of the magnitude, no prefix and no leading zeros. */
static size_t fmt_hex_abs(uint64_t mag, char *buf) {
    static const char digits[] = "0123456789abcdef";
    char tmp[17];
    size_t n = 0, i;

    if (mag == 0) {
        buf[0] = '0';
        return 1;
    }
    while (mag) {
        tmp[n++] = digits[mag & 0xF];
        mag >>= 4;
    }
    for (i = 0; i < n; i++)
        buf[i] = tmp[n - 1 - i];
    return n;
}

static size_t fmt_hex(const CtVal *v, char *buf) {
    size_t n = 0;
    uint64_t mag;

    if (v->sgn && norm_s(v) < 0) {
        buf[n++] = '-';
        mag = (uint64_t)0 - (uint64_t)norm_s(v);
    } else {
        mag = v->sgn ? (uint64_t)norm_s(v) : norm_u(v);
    }
    return n + fmt_hex_abs(mag, buf + n);
}

static size_t fmt_utf8(uint32_t cp, char *b) {
    if (cp < 0x80) {
        b[0] = (char)cp;
        return 1;
    }
    if (cp < 0x800) {
        b[0] = (char)(0xC0 | (cp >> 6));
        b[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp < 0x10000) {
        b[0] = (char)(0xE0 | (cp >> 12));
        b[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        b[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    b[0] = (char)(0xF0 | (cp >> 18));
    b[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    b[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
    b[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
}

static int wrong_kind(CtCtx *cx, const CtCall *call, const char *what,
                      const char *want, const CtVal *v) {
    ct_trap(cx, 308, call->pos, "%s: %s is %s, expected %s", call->in->name, what,
            v ? ctv_kind_name(v->k) : "nothing", want);
    return 1;
}

static int bi_concat(CtCtx *cx, const CtCall *call, CtVal *out) {
    size_t total = 0, off = 0;
    char *b;

    for (uint32_t i = 0; i < call->nargs; i++) {
        const CtVal *v = call->args[i];

        if (!v || v->k != CV_STR) {
            char what[32];

            snprintf(what, sizeof what, "part %u", i + 1);
            return wrong_kind(cx, call, what, "str", v);
        }
        total += v->as.s.n;
    }
    if (bill(cx, total, call->pos))
        return 1;
    b = arena_alloc(cx->sema->arena, total + 1);
    for (uint32_t i = 0; i < call->nargs; i++) {
        const CtVal *v = call->args[i];

        if (v->as.s.n)
            memcpy(b + off, v->as.s.p, v->as.s.n);
        off += v->as.s.n;
    }
    b[off] = 0;
    *out = *mk_str(cx, b, off);
    return 0;
}

static int bi_to_text(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v = call->nargs ? call->args[0] : NULL;
    char buf[64];
    size_t n;

    if (!v)
        return wrong_kind(cx, call, "argument", "an integer, bool or char", NULL);
    switch (v->k) {
    case CV_INT:
        n = fmt_dec(v, buf, sizeof buf);
        break;
    case CV_BOOL:
        n = (size_t)snprintf(buf, sizeof buf, "%s", v->as.b ? "true" : "false");
        break;
    case CV_CHAR:
        n = fmt_utf8(v->as.ch, buf);
        break;
    default:
        return wrong_kind(cx, call, "argument", "an integer, bool or char", v);
    }
    if (bill(cx, n, call->pos))
        return 1;
    *out = *copy_str(cx, buf, n);
    return 0;
}

static int bi_to_hex(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v = call->nargs ? call->args[0] : NULL;
    char buf[24];
    size_t n;

    if (!v || v->k != CV_INT)
        return wrong_kind(cx, call, "argument", "an integer", v);
    n = fmt_hex(v, buf);
    if (bill(cx, n, call->pos))
        return 1;
    *out = *copy_str(cx, buf, n);
    return 0;
}

static int bi_bytes(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v = call->nargs ? call->args[0] : NULL;
    CtVal *r, *elems;

    if (!v || v->k != CV_STR)
        return wrong_kind(cx, call, "argument", "str", v);
    if (bill(cx, v->as.s.n, call->pos))
        return 1;
    r = ctv_new(cx, CV_ARRAY);
    elems = arena_alloc(cx->sema->arena, (v->as.s.n ? v->as.s.n : 1) * sizeof *elems);
    for (size_t i = 0; i < v->as.s.n; i++)
        elems[i] = *ctv_int(cx, (unsigned char)v->as.s.p[i], 8, false);
    r->as.arr.v = elems;
    r->as.arr.n = v->as.s.n;
    *out = *r;
    return 0;
}

static int bi_from_bytes(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v = call->nargs ? call->args[0] : NULL;
    const CtVal *arr = NULL;
    const char *bp = NULL;
    size_t n;
    char *b;

    if (!v || (v->k != CV_ARRAY && v->k != CV_SLICE && v->k != CV_BYTES))
        return wrong_kind(cx, call, "argument", "[N]u8 or []u8", v);
    if (v->k == CV_BYTES) {
        bp = v->as.s.p;
        n = v->as.s.n;
    } else {
        arr = v;
        n = v->as.arr.n;
        for (size_t i = 0; i < n; i++)
            if (v->as.arr.v[i].k != CV_INT)
                return wrong_kind(cx, call, "argument", "[N]u8 or []u8", &v->as.arr.v[i]);
    }
    if (bill(cx, n, call->pos))
        return 1;
    b = arena_alloc(cx->sema->arena, n + 1);
    if (bp)
        memcpy(b, bp, n);
    else
        for (size_t i = 0; i < n; i++)
            b[i] = (char)(uint8_t)arr->as.arr.v[i].as.i;
    b[n] = 0;
    *out = *mk_str(cx, b, n);
    return 0;
}

/* E607 reasons of spec/lib/meta.md §5.7: empty, bad character, starts with a
 * digit, reserved word.  Contextual words are ordinary identifiers. */
static const char *ident_reason(const char *p, size_t n) {
    if (n == 0)
        return "is empty";
    if (p[0] >= '0' && p[0] <= '9')
        return "starts with a digit";
    if (!((p[0] >= 'A' && p[0] <= 'Z') || (p[0] >= 'a' && p[0] <= 'z') || p[0] == '_'))
        return "has an invalid first character";
    for (size_t i = 1; i < n; i++) {
        char c = p[i];

        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '_'))
            return "has an invalid character";
    }
    if (kw_lookup(p, n) != KW_NONE)
        return "is a reserved word";
    return NULL;
}

static int bi_ident(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *v = call->nargs ? call->args[0] : NULL;
    const char *reason;
    Token *tk;
    CtVal *r;

    if (!v || v->k != CV_STR)
        return wrong_kind(cx, call, "argument", "str", v);
    reason = ident_reason(v->as.s.p, v->as.s.n);
    if (reason) {
        ct_trap(cx, 607, call->pos, "ident(): \"%.*s\" %s", (int)v->as.s.n,
                v->as.s.p, reason);
        return 1;
    }
    if (bill(cx, v->as.s.n, call->pos))
        return 1;
    /* A synthetic token with no source file: its spelling comes from the
     * interned name, and its position is the call site (Q153).  Stamp 0 makes
     * it bind in the calling unit (Q152). */
    tk = arena_alloc(cx->sema->arena, sizeof *tk);
    memset(tk, 0, sizeof *tk);
    tk->kind = TK_IDENT;
    tk->sym = intern(cx->sema->in, v->as.s.p, v->as.s.n);
    r = ct_tok_new(cx, NULL, (TokSlice){ tk, 1 }, PC_IDENT, 0, call->pos);
    *out = *r;
    return 0;
}

static int bi_cstr(CtCtx *cx, const CtCall *call, CtVal *out) {
    const CtVal *s = call->nargs > 0 ? call->args[0] : NULL;
    const uint8_t *p;
    size_t n, i;
    Sb sb;
    HirScope *defscope;

    if (!s || s->k != CV_STR) {
        ct_trap(cx, 308, call->pos, "cstr() expects a compile-time str");
        return 1;
    }
    p = (const uint8_t *)s->as.s.p;
    n = s->as.s.n;
    for (i = 0; i < n; i++) {
        if (p[i] == 0) {
            ct_trap(cx, 601, call->pos,
                    "cstr: interior NUL byte at offset %zu", i);
            return 1;
        }
    }
    if (bill(cx, n, call->pos))
        return 1;
    sb_init(&sb);
    sb_puts(&sb, "unsafe { cstr_lit(\"");
    for (i = 0; i < n; i++)
        sb_printf(&sb, "\\x%02x", (unsigned)p[i]);
    sb_puts(&sb, "\") }");
    if (ct_parse_text(cx, sb_str(&sb), sb_len(&sb), PC_EXPR, call->pos, out)) {
        sb_free(&sb);
        return 1;
    }
    sb_free(&sb);
    defscope = (call->def && call->def->unit) ? call->def->unit->scope : cx->scope;
    out->as.tok.scope = defscope;
    if (out->as.tok.hyg > 0 && out->as.tok.hyg <= cx->sema->nhyg) {
        HygEntry *he = &cx->sema->hyg[out->as.tok.hyg - 1];

        he->defscope = defscope;
        he->macro = (HirDef *)call->def;
    }
    return 0;
}

void ct_register_meta_str(void) {
    (void)ct_register_intrinsic("std/meta", "concat", bi_concat);
    (void)ct_register_intrinsic("std/meta", "to_text", bi_to_text);
    (void)ct_register_intrinsic("std/meta", "to_hex", bi_to_hex);
    (void)ct_register_intrinsic("std/meta", "bytes", bi_bytes);
    (void)ct_register_intrinsic("std/meta", "from_bytes", bi_from_bytes);
    (void)ct_register_intrinsic("std/meta", "ident", bi_ident);
    (void)ct_register_intrinsic("std/str", "cstr", bi_cstr);
}
