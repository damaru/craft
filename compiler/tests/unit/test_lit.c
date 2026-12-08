#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "lexfix.h"
#include "syntax/ast_priv.h"
#include "syntax/lit.h"

#include <stdlib.h>

int main(void) {
    Fix f;
    Node n;
    char *buf = NULL;
    size_t len = 0;
    FILE *mem;

    memset(&n, 0, sizeof n);
    n.kind = NK_INT;
    n.val = 42;
    CHECK(lit_int_fits(&n, 8, false));
    CHECK(lit_int_fits(&n, 6, false));
    CHECK(!lit_int_fits(&n, 5, false));
    CHECK(lit_int_fits(&n, 8, true));
    n.val = 200;
    CHECK(!lit_int_fits(&n, 8, true));
    CHECK(lit_int_fits(&n, 8, false));
    n.val = 128;
    CHECK(lit_int_fits_neg(&n, 8));
    n.val = 129;
    CHECK(!lit_int_fits_neg(&n, 8));
    n.val = 255;
    CHECK(lit_int_fits(&n, 8, false));
    n.val = 256;
    CHECK(!lit_int_fits(&n, 8, false));

    fix_open(&f, "x");
    n.name = intern(f.in, "3.5", 3);
    CHECK(lit_float_value(f.ast, &n) == 3.5);
    fix_close(&f);

    mem = open_memstream(&buf, &len);
    lit_escape(mem, "a\"b\n\t", 5);
    fclose(mem);
    CHECK_EQ_STR(buf, "a\\\"b\\n\\t");
    free(buf);

    TEST_MAIN_END()
}
