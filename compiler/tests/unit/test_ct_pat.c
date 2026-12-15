/* CT pattern matching, at the level the interpreter sees it.

   HP_OR used to clear `cx->trapping` after every failed alternative, so a trap
   raised inside the first alternative -- fuel exhaustion, a division by zero in
   a guard, anything that set the flag -- was reset and the match carried on as
   if nothing had happened: the diagnostic was recorded, the interpreter thought
   it was healthy, and a later E600 the caller expected never appeared.

   The matcher is now tri-state (matched / no match / failed), so a plain
   mismatch never sets the flag and nothing has to clear it.  These cases are
   only expressible here: a `var <or-pattern>` statement does not parse, and a
   `comptime fn` body cannot reach HP_OR any other way (match statements are not
   interpreted yet). */

#include "harness.h"
#include "ct/ct_int.h"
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

static HirExpr *lit(Sema *s, uint64_t mag) {
    HirExpr *e = hexpr_new(s, HX_INT, (Pos){ 0, 0 });

    e->lit.u.i.mag = mag;
    return e;
}

static HirPat *pat(Sema *s, uint32_t kind) {
    HirPat *p = arena_alloc(s->arena, sizeof *p);

    memset(p, 0, sizeof *p);
    p->kind = kind;
    return p;
}

static HirPat *lit_pat(Sema *s, uint64_t mag) {
    HirPat *p = pat(s, HP_LIT);

    p->lit = lit(s, mag);
    return p;
}

static HirPat *or_pat(Sema *s, HirPat *a, HirPat *b) {
    HirPat *p = pat(s, HP_OR);

    p->kids = arena_alloc(s->arena, 2 * sizeof *p->kids);
    p->kids[0] = a;
    p->kids[1] = b;
    p->n = 2;
    return p;
}

int main(void) {
    Sema *s = sema_new(NULL);
    CtCtx *cx = cx_new(s, 1000);
    CtVal *v = ctv_int(cx, 2, 32, true);
    Pos at = { 0, 0 };

    /* A plain mismatch in the first alternative is not a trap: the second one
     * matches and the context is not trapping. */
    CHECK_EQ_INT(ct_bind_pat(cx, or_pat(s, lit_pat(s, 1), lit_pat(s, 2)), v), 0);
    CHECK_EQ_INT((int)cx->trapping, 0);

    /* No alternative matches: one E601, and the flag is up. */
    {
        HirPat *p = or_pat(s, lit_pat(s, 1), lit_pat(s, 3));

        CHECK_EQ_INT(ct_bind_pat(cx, p, v), 1);
        CHECK_EQ_INT((int)cx->trapping, 1);
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);
        CHECK_EQ_INT(ct_step(cx, at), 1);          /* the failure sticks */
        cx->trapping = false;
        sema_free(s);

        s = sema_new(NULL);
        cx = cx_new(s, 1000);
        v = ctv_int(cx, 2, 32, true);
    }

    /* A trap inside the first alternative (1 / 0) must stop the match, not be
     * swallowed so that the second alternative can win. */
    {
        HirPat *a = pat(s, HP_LIT);
        HirPat *p;

        a->lit = hexpr_new(s, HX_BINARY, at);
        a->lit->op = BIN_DIV;
        a->lit->a = lit(s, 1);
        a->lit->b = lit(s, 0);
        p = or_pat(s, a, lit_pat(s, 2));
        CHECK_EQ_INT(ct_bind_pat(cx, p, v), 1);
        CHECK_EQ_INT((int)cx->trapping, 1);
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);   /* E601 div by zero */
        cx->trapping = false;
        sema_free(s);

        s = sema_new(NULL);
        cx = cx_new(s, 1000);
        v = ctv_int(cx, 2, 32, true);
    }

    /* A flag that was already up when the alternation began is not cleared by a
     * later alternative succeeding. */
    cx->trapping = true;
    CHECK_EQ_INT(ct_bind_pat(cx, or_pat(s, lit_pat(s, 2), lit_pat(s, 9)), v), 1);
    CHECK_EQ_INT((int)cx->trapping, 1);

    sema_free(s);
    TEST_MAIN_END()
}
