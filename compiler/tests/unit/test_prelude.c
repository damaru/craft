#include "harness.h"
#include "sema/prelude.h"
#include "sema/scope.h"
#include "sema/sema.h"

#include <string.h>

int main(void) {
    Sema *s = sema_new(NULL);
    Sym i32 = intern(s->in, "i32", 3);
    Sym vec = intern(s->in, "vec", 3);
    Sym mask = intern(s->in, "mask", 4);
    Sym f16 = intern(s->in, "f16", 3);
    Sym select = intern(s->in, "select", 6);
    Sym inline_ = intern(s->in, "inline", 6);
    HirDef *d;

    d = prelude_prim(s, i32);
    CHECK(d != NULL);
    CHECK_EQ_INT(d->kind, DK_PRIM);
    CHECK(prelude_prim(s, i32) == d);                 /* cached */
    CHECK(prelude_prim(s, vec) != NULL);
    CHECK_EQ_INT(prelude_prim(s, vec)->kind, DK_CTOR);
    CHECK_EQ_INT(prelude_prim(s, mask)->kind, DK_CTOR);
    CHECK(prelude_prim(s, intern(s->in, "not_a_type", 10)) == NULL);

    CHECK_EQ_INT(prelude_reserved(s, f16), RS_ALWAYS);
    CHECK(prelude_is_reserved(s, f16));
    CHECK_EQ_INT(prelude_reserved(s, select), RS_TYPEPOS);
    CHECK(!prelude_is_reserved(s, select));           /* only in type position */
    CHECK_EQ_INT(prelude_reserved(s, inline_), RS_PRAGMA);
    CHECK_EQ_INT(prelude_reserved(s, i32), RS_NONE);

    CHECK(wk_get(s, WK_OPTION) != NULL);
    CHECK_EQ_STR(intern_str(s->in, wk_get(s, WK_RESULT)->name, NULL), "Result");
    CHECK(prelude_load(s) >= 0);                     /* loads compiler/prelude when run from the repo root */
    if (prelude_load(s) > 0) {
        CHECK(scope_member(prelude_scope(s), intern(s->in, "Option", 6)) != NULL);
        CHECK(scope_member(prelude_scope(s), intern(s->in, "Result", 6)) != NULL);
        CHECK(wk_get(s, WK_OPTION) != NULL);
    }
    CHECK(wk_get(s, WK_COUNT) == NULL);
    CHECK(wk_get(s, (WkId)99) == NULL);

    sema_free(s);
    TEST_MAIN_END()
}
