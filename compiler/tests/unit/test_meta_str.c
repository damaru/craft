#include "harness.h"
#include "base/diag_int.h"
#include "ct/ct_int.h"
#include "ct/meta_str.h"
#include "sema/sema.h"

#include <string.h>

static CtCtx *cx_new(Sema *s, uint64_t budget) {
    CtCtx *cx = arena_alloc(s->arena, sizeof *cx);

    memset(cx, 0, sizeof *cx);
    cx->sema = s;
    cx->budget = budget;
    cx->max_depth = 8;
    return cx;
}

static CtVal *mktext(CtCtx *cx, const char *p, size_t n) {
    CtVal *v = ctv_new(cx, CV_STR);

    v->as.s.p = p;
    v->as.s.n = n;
    return v;
}

static int call(CtCtx *cx, const char *name, CtVal **args, uint32_t n, CtVal *out) {
    const CtIntrinsic *in = ct_intrinsic("std/meta", name);
    CtCall c;

    if (!in) {
        fprintf(stderr, "missing intrinsic %s\n", name);
        sc_fails++;
        return 1;
    }
    c.in = in;
    c.args = (const CtVal *const *)args;
    c.nargs = n;
    c.pos = (Pos){ 0, 0 };
    return in->fn(cx, &c, out);
}

static long last_code(Sema *s) {
    Diags *d = s->diags;

    return d->n ? (long)d->v[d->n - 1].code : 0;
}

static const char *last_msg(Sema *s) {
    Diags *d = s->diags;

    return d->n ? d->v[d->n - 1].msg : "";
}

static void check_text(const CtVal *v, const char *want) {
    size_t n = strlen(want);

    CHECK(v && (v->k == CV_STR || v->k == CV_BYTES));
    CHECK_EQ_INT(v ? v->as.s.n : 0, n);
    CHECK(v && v->as.s.n == n && memcmp(v->as.s.p, want, n) == 0);
}

int main(void) {
    Sema *s = sema_new(NULL);
    CtCtx *cx = cx_new(s, 0);
    CtVal *out;
    Pos at = { 0, 0 };

    ct_register_meta_str();

    /* concat of two and three parts, and zero parts. */
    {
        CtVal *a[2] = { mktext(cx, "foo", 3), mktext(cx, "bar", 3) };
        CtVal *b[3] = { mktext(cx, "a", 1), mktext(cx, "b", 1), mktext(cx, "c", 1) };

        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "concat", a, 2, out), 0);
        check_text(out, "foobar");
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "concat", b, 3, out), 0);
        check_text(out, "abc");
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "concat", NULL, 0, out), 0);
        check_text(out, "");
    }

    /* to_text: i32, u8, bool, char (UTF-8). */
    {
        CtVal *a[1];
        CtVal *v;

        v = ctv_int(cx, -42, 32, true);
        a[0] = v;
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "to_text", a, 1, out), 0);
        check_text(out, "-42");

        v = ctv_int(cx, 255, 8, false);
        a[0] = v;
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "to_text", a, 1, out), 0);
        check_text(out, "255");

        a[0] = ctv_bool(cx, true);
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "to_text", a, 1, out), 0);
        check_text(out, "true");

        v = ctv_new(cx, CV_CHAR);
        v->as.ch = 0xE9;                       /* U+00E9, two UTF-8 bytes */
        a[0] = v;
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "to_text", a, 1, out), 0);
        check_text(out, "\xC3\xA9");
    }

    /* to_hex: unsigned, negative (magnitude only) and zero. */
    {
        CtVal *a[1];
        CtVal *v;

        v = ctv_int(cx, 255, 8, false);
        a[0] = v;
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "to_hex", a, 1, out), 0);
        check_text(out, "ff");

        v = ctv_int(cx, -16, 32, true);
        a[0] = v;
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "to_hex", a, 1, out), 0);
        check_text(out, "-10");

        v = ctv_int(cx, 0, 32, true);
        a[0] = v;
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "to_hex", a, 1, out), 0);
        check_text(out, "0");
    }

    /* bytes/from_bytes round trip, including a NUL byte. */
    {
        CtVal *a[1];
        CtVal *iv = mktext(cx, "a\0b", 3);
        CtVal *arr;

        a[0] = iv;
        arr = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "bytes", a, 1, arr), 0);
        CHECK_EQ_INT(arr->k, CV_ARRAY);
        CHECK_EQ_INT(arr->as.arr.n, 3);
        CHECK(arr->as.arr.v[0].k == CV_INT && arr->as.arr.v[0].as.i == 'a');
        CHECK(arr->as.arr.v[1].k == CV_INT && arr->as.arr.v[1].as.i == 0);
        CHECK(arr->as.arr.v[2].k == CV_INT && arr->as.arr.v[2].as.i == 'b');

        a[0] = arr;
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "from_bytes", a, 1, out), 0);
        CHECK_EQ_INT(out->k, CV_STR);
        CHECK_EQ_U64(out->as.s.n, 3);
        CHECK(memcmp(out->as.s.p, "a\0b", 3) == 0);
    }

    /* ident: accepted, and the two E607 conditions are distinguishable. */
    {
        CtVal *a[1];

        a[0] = mktext(cx, "foo", 3);
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "ident", a, 1, out), 0);
        CHECK_EQ_INT(out->k, CV_TOKEN);
        CHECK_EQ_INT(out->as.tok.cat, PC_IDENT);
        CHECK_EQ_INT(out->as.tok.toks.n, 1);
        CHECK_EQ_INT(out->as.tok.toks.v[0].kind, TK_IDENT);
        CHECK_EQ_STR(intern_str(s->in, out->as.tok.toks.v[0].sym, NULL), "foo");

        a[0] = mktext(cx, "1x", 2);
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "ident", a, 1, out), 1);
        CHECK_EQ_INT(last_code(s), 607);
        CHECK(strstr(last_msg(s), "digit") != NULL);
        cx->trapping = false;

        a[0] = mktext(cx, "fn", 2);
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "ident", a, 1, out), 1);
        CHECK_EQ_INT(last_code(s), 607);
        CHECK(strstr(last_msg(s), "reserved") != NULL);
        cx->trapping = false;
    }

    /* Fuel: one call step plus one per started 64 bytes. */
    {
        static char p32[32], p33[33];
        CtVal *a[2];
        uint64_t before;

        memset(p32, 'a', sizeof p32);
        memset(p33, 'b', sizeof p33);

        a[0] = mktext(cx, p32, 32);
        a[1] = mktext(cx, p32, 32);
        before = cx->steps;
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "concat", a, 2, out), 0);       /* 64 bytes: 2 steps */
        CHECK_EQ_U64(cx->steps - before, 2);

        a[0] = mktext(cx, p33, 33);
        a[1] = mktext(cx, p32, 32);
        before = cx->steps;
        out = ctv_new(cx, CV_VOID);
        CHECK_EQ_INT(call(cx, "concat", a, 2, out), 0);       /* 65 bytes: 3 steps */
        CHECK_EQ_U64(cx->steps - before, 3);
    }

    (void)at;
    sema_free(s);
    TEST_MAIN_END()
}
