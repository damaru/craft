#include "ct_int.h"

#include <stdio.h>
#include <string.h>

#include "sema/sema.h"

const char *ctv_kind_name(CtKind k) {
    switch (k) {
    case CV_VOID: return "void";
    case CV_INT: return "int";
    case CV_FLOAT: return "float";
    case CV_BOOL: return "bool";
    case CV_CHAR: return "char";
    case CV_STR: return "str";
    case CV_BYTES: return "bytes";
    case CV_ARRAY: return "array";
    case CV_TUPLE: return "tuple";
    case CV_STRUCT: return "struct";
    case CV_ENUM: return "enum";
    case CV_SLICE: return "slice";
    case CV_TYPE: return "type";
    case CV_TOKEN: return "token";
    case CV_TOKBUF: return "tokens";
    case CV_PROP: return "prop";
    }
    return "?";
}

CtVal *ctv_new(CtCtx *cx, CtKind k) {
    CtVal *v = arena_alloc(cx->sema->arena, sizeof *v);

    memset(v, 0, sizeof *v);
    v->k = k;
    return v;
}

CtVal *ctv_int(CtCtx *cx, int64_t v, int bits, bool sgn) {
    CtVal *r = ctv_new(cx, CV_INT);

    r->bits = (int8_t)bits;
    r->sgn = sgn;
    r->as.i = v;
    return r;
}

CtVal *ctv_bool(CtCtx *cx, bool b) {
    CtVal *r = ctv_new(cx, CV_BOOL);

    r->as.b = b;
    return r;
}

CtVal *ctv_copy(CtCtx *cx, const CtVal *v) {
    CtVal *r;

    if (!v)
        return NULL;
    r = ctv_new(cx, v->k);
    *r = *v;
    if (v->k == CV_ARRAY || v->k == CV_TUPLE || v->k == CV_SLICE) {
        CtVal *elems = arena_alloc(cx->sema->arena, v->as.arr.n * sizeof *elems);

        for (size_t i = 0; i < v->as.arr.n; i++)
            elems[i] = *ctv_copy(cx, &v->as.arr.v[i]);
        r->as.arr.v = elems;
    } else if (v->k == CV_STR || v->k == CV_BYTES) {
        char *p = arena_alloc(cx->sema->arena, v->as.s.n + 1);

        if (v->as.s.n)
            memcpy(p, v->as.s.p, v->as.s.n);
        p[v->as.s.n] = 0;
        r->as.s.p = p;
    } else if (v->k == CV_TOKBUF) {
        const CtVal **elems = v->as.tokbuf.n
            ? arena_alloc(cx->sema->arena, v->as.tokbuf.n * sizeof *elems) : NULL;

        for (size_t i = 0; i < v->as.tokbuf.n; i++)
            elems[i] = v->as.tokbuf.v[i];
        r->as.tokbuf.v = elems;
        r->as.tokbuf.cap = v->as.tokbuf.n;
    }
    return r;
}

size_t ctv_seq_len(const CtVal *v) {
    if (!v)
        return 0;
    if (v->k == CV_TOKBUF)
        return v->as.tokbuf.n;
    if (v->k == CV_ARRAY || v->k == CV_TUPLE || v->k == CV_SLICE)
        return v->as.arr.n;
    return 0;
}

const CtVal *ctv_seq_at(const CtVal *v, size_t i) {
    if (!v || i >= ctv_seq_len(v))
        return NULL;
    if (v->k == CV_TOKBUF)
        return v->as.tokbuf.v[i];
    return &v->as.arr.v[i];
}


bool ctv_eq(const CtVal *a, const CtVal *b) {
    if (!a || !b)
        return a == b;
    if (a->k != b->k)
        return false;
    switch (a->k) {
    case CV_VOID: return true;
    case CV_INT: return a->bits == b->bits && a->sgn == b->sgn && a->as.i == b->as.i;
    case CV_FLOAT: return a->bits == b->bits && a->as.f == b->as.f;
    case CV_BOOL: return a->as.b == b->as.b;
    case CV_CHAR: return a->as.ch == b->as.ch;
    case CV_STR:
    case CV_BYTES:
        return a->as.s.n == b->as.s.n &&
               (a->as.s.n == 0 || memcmp(a->as.s.p, b->as.s.p, a->as.s.n) == 0);
    case CV_ARRAY:
    case CV_TUPLE:
    case CV_SLICE:
        if (a->as.arr.n != b->as.arr.n)
            return false;
        for (size_t i = 0; i < a->as.arr.n; i++)
            if (!ctv_eq(&a->as.arr.v[i], &b->as.arr.v[i]))
                return false;
        return true;
    case CV_TOKBUF:
        if (a->as.tokbuf.n != b->as.tokbuf.n)
            return false;
        for (size_t i = 0; i < a->as.tokbuf.n; i++)
            if (!ctv_eq(a->as.tokbuf.v[i], b->as.tokbuf.v[i]))
                return false;
        return true;
    case CV_ENUM:
        return a->as.agg.def == b->as.agg.def && a->as.agg.variant == b->as.agg.variant;
    case CV_STRUCT:
        if (a->as.agg.def != b->as.agg.def || a->as.agg.n != b->as.agg.n)
            return false;
        for (size_t i = 0; i < a->as.agg.n; i++)
            if (!ctv_eq(&a->as.agg.v[i], &b->as.agg.v[i]))
                return false;
        return true;
    case CV_TYPE: return a->as.ty == b->as.ty;
    default: return false;
    }
}

void ctv_print(Sb *out, const CtVal *v) {
    if (!v) {
        sb_puts(out, "<null>");
        return;
    }
    switch (v->k) {
    case CV_INT:
        sb_printf(out, "%lld", (long long)v->as.i);
        break;
    case CV_FLOAT:
        sb_printf(out, "%.17g", v->as.f);
        break;
    case CV_BOOL:
        sb_puts(out, v->as.b ? "true" : "false");
        break;
    case CV_CHAR:
        sb_printf(out, "'%u'", (unsigned)v->as.ch);
        break;
    case CV_STR:
    case CV_BYTES:
        sb_putc(out, '"');
        for (size_t i = 0; i < v->as.s.n; i++) {
            unsigned char c = (unsigned char)v->as.s.p[i];

            if (c == '"' || c == '\\')
                sb_putc(out, '\\');
            if (c >= 32 && c < 127)
                sb_putc(out, (char)c);
            else
                sb_printf(out, "\\x%02x", c);
        }
        sb_putc(out, '"');
        break;
    case CV_ARRAY:
    case CV_TUPLE:
    case CV_SLICE:
        sb_putc(out, '[');
        for (size_t i = 0; i < v->as.arr.n; i++) {
            if (i)
                sb_puts(out, ", ");
            ctv_print(out, &v->as.arr.v[i]);
        }
        sb_putc(out, ']');
        break;
    case CV_TOKBUF:
        sb_puts(out, "tokens[");
        for (size_t i = 0; i < v->as.tokbuf.n; i++) {
            if (i)
                sb_puts(out, ", ");
            ctv_print(out, v->as.tokbuf.v[i]);
        }
        sb_putc(out, ']');
        break;
    case CV_ENUM:
        sb_printf(out, "enum#%u", (unsigned)v->as.agg.variant);
        break;
    case CV_STRUCT:
        sb_puts(out, "struct{");
        for (size_t i = 0; i < v->as.agg.n; i++) {
            if (i)
                sb_puts(out, ", ");
            ctv_print(out, &v->as.agg.v[i]);
        }
        sb_putc(out, '}');
        break;
    case CV_TYPE:
        sb_puts(out, "type");
        break;
    case CV_VOID:
        sb_puts(out, "void");
        break;
    default:
        sb_puts(out, ctv_kind_name(v->k));
        break;
    }
}
