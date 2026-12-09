#include "harness.h"
#include "ct/ct_int.h"
#include "sema/sema.h"

#include <string.h>

static CtCtx *cx_new(Sema *s) {
    CtCtx *cx = arena_alloc(s->arena, sizeof *cx);

    memset(cx, 0, sizeof *cx);
    cx->sema = s;
    cx->budget = 1000;
    cx->max_depth = 256;
    return cx;
}

int main(void) {
    Sema *s = sema_new(NULL);
    CtCtx *cx = cx_new(s);
    CtVal *a = ctv_int(cx, 41, 32, true);
    CtVal *b = ctv_int(cx, 41, 32, true);
    CtVal *c = ctv_int(cx, -1, 8, true);
    Sb out;

    CHECK(a != NULL);
    CHECK_EQ_INT(a->k, CV_INT);
    CHECK_EQ_INT(a->bits, 32);
    CHECK(ctv_eq(a, b));
    CHECK(!ctv_eq(a, c));
    CHECK(ctv_eq(ctv_bool(cx, true), ctv_bool(cx, true)));
    CHECK(!ctv_eq(NULL, a));

    {
        CtVal *cp = ctv_copy(cx, a);

        CHECK(cp != a);
        CHECK(ctv_eq(cp, a));
        cp->as.i = 7;
        CHECK_EQ_INT((int)a->as.i, 41);
    }

    sb_init(&out);
    ctv_print(&out, a);
    CHECK_EQ_STR(sb_str(&out), "41");
    sb_clear(&out);
    ctv_print(&out, ctv_bool(cx, false));
    CHECK_EQ_STR(sb_str(&out), "false");
    sb_free(&out);

    sema_free(s);
    TEST_MAIN_END()
}
