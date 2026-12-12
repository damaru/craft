#include "harness.h"
#include "sema/scope.h"
#include "sema/sema.h"

#include <string.h>

int main(void) {
    Sema *s = sema_new(NULL);
    HirScope *unit = scope_new(s, NULL, 1);
    HirScope *block = scope_new(s, unit, 3);
    Sym x = intern(s->in, "x", 1);
    Sym y = intern(s->in, "y", 1);
    HirDef *a = hdef_new(s, DK_LOCAL, x, (Pos){ 0, 0 }, NULL);
    HirDef *b = hdef_new(s, DK_LOCAL, x, (Pos){ 0, 0 }, NULL);
    HirDef *c = hdef_new(s, DK_LOCAL, y, (Pos){ 0, 0 }, NULL);

    a->seq = 0;
    c->seq = 1;
    b->seq = 2;
    CHECK(scope_declare(unit, a) == NULL);
    CHECK(scope_declare(unit, c) == NULL);
    CHECK(scope_declare(unit, b) == a);                 /* same scope clash */
    CHECK(scope_declare(block, b) == NULL);             /* inner scope shadows */

    CHECK(scope_lookup(block, x, 0, UINT32_MAX) == b);
    CHECK(scope_lookup(unit, x, 0, UINT32_MAX) == a);
    CHECK(scope_lookup(block, y, 0, UINT32_MAX) == c);
    CHECK(scope_lookup(block, intern(s->in, "z", 1), 0, UINT32_MAX) == NULL);

    /* seq_limit hides the inner declaration, the outer one shows */
    CHECK(scope_lookup(block, x, 0, 2) == a);
    CHECK(scope_lookup(block, x, 0, 0) == NULL);
    /* Q152: a def is visible only in its own hygiene context.  A different
       key matches neither the hygienic def nor an ordinary one -- a stamped
       name is resolved through its definition site (hyg_lookup_use), so it
       can never be captured by a caller's local of the same spelling. */
    b->hyg = 7;
    CHECK(scope_lookup(block, x, 9, UINT32_MAX) == NULL);
    CHECK(scope_lookup(block, x, 7, UINT32_MAX) == b);
    CHECK(scope_lookup(block, x, 0, UINT32_MAX) == a);

    CHECK(scope_member(unit, y) == c);
    CHECK(scope_member(NULL, y) == NULL);

    sema_free(s);
    TEST_MAIN_END()
}
