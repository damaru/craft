#include "harness.h"
#include "ct/ct.h"
#include "ct/value.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "syntax/parser.h"
#include "syntax/lexer.h"
#include "syntax/ast_priv.h"

#include <math.h>
#include <string.h>

static uint64_t fold(Sema *s, const char *src, int bits, int *rc) {
    ParseOpts po;
    Node *n;
    HirExpr *e;
    uint64_t out = 0;

    FileId f = srcmap_add(s->map, "f.craft", src, strlen(src));
    TokVec tv;
    unsigned nerr = 0;

    memset(&po, 0, sizeof po);
    tv = lex_file(s->ast, f, &nerr);
    n = (Node *)parse_tokens(s->ast, tv.v, tv.n - 1, PC_EXPR, 0, &po);
    e = hir_expr(s, NULL, UINT32_MAX, n);
    *rc = e ? ct_fold_float(s, e, bits, &out) : 1;
    return out;
}

int main(void) {
    Sema *s = sema_new(NULL);
    int rc = 0;
    uint64_t bits;
    double d;

    bits = fold(s, "1.0 / 2.0", 64, &rc);
    CHECK_EQ_INT(rc, 0);
    memcpy(&d, &bits, sizeof d);
    CHECK(fabs(d - 0.5) < 1e-12);

    bits = fold(s, "1.0 / 0.0", 64, &rc);
    CHECK_EQ_INT(rc, 0);
    memcpy(&d, &bits, sizeof d);
    CHECK(isinf(d) && d > 0);

    bits = fold(s, "0.0 / 0.0", 64, &rc);
    CHECK_EQ_INT(rc, 0);
    memcpy(&d, &bits, sizeof d);
    CHECK(isnan(d));

    bits = fold(s, "1.0 / 2.0", 32, &rc);
    CHECK_EQ_INT(rc, 0);
    {
        float f;

        uint32_t u = (uint32_t)bits;

        memcpy(&f, &u, sizeof f);
        CHECK(fabsf(f - 0.5f) < 1e-6f);
    }

    (void)fold(s, "1 + 2", 64, &rc);
    CHECK_EQ_INT(rc, 1);                                       /* integers are not floats (E603) */

    sema_free(s);
    TEST_MAIN_END()
}
