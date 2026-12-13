#include "harness.h"

#include <string.h>

#include "base/intern.h"
#include "sema/adt_host.h"
#include "sema/hir.h"
#include "sema/typer.h"
#include "sema/types.h"

/* B08/B39: the TyHost over HIR and the LayoutTypeOps adapter both carry the
   TyCtx they answer for in `self`/`cx`.  Both used to be a single process-wide
   table whose context field was overwritten by every call, so a second
   compilation rebound the table the first one was holding: a name was then
   spelled through the wrong interner and a layout question answered through
   the wrong host.  Each context must get its own table, and a table obtained
   for one context must keep answering for it after another context asks. */

static void test_adt_host(Arena *a) {
    Interner *in_a = intern_new();
    Interner *in_b = intern_new();
    TyCtx *tca = tyctx_new(a, in_a);
    TyCtx *tcb = tyctx_new(a, in_b);
    const TyHost *ha, *hb;
    Module mod;
    HirUnit unit;
    HirDef held;
    uint32_t flags_and_back;

    memset(&mod, 0, sizeof mod);
    memset(&unit, 0, sizeof unit);
    memset(&held, 0, sizeof held);
    /* a prelude `Held` struct: the host decides ADF_HELD by spelling the
       declaration's name through the host's own TyCtx interner */
    mod.root = "prelude";
    unit.mod = &mod;
    held.kind = DK_STRUCT;
    held.name = intern(in_a, "Held", 4);
    held.unit = &unit;

    ha = adt_host(tca);
    CHECK(ha != NULL && ha->self != NULL);
    CHECK((ha->flags(ha->self, &held, NULL) & ADF_HELD) != 0);

    hb = adt_host(tcb);
    CHECK(hb != NULL && hb->self != NULL);
    CHECK(ha != hb);                       /* one table per context */
    CHECK(ha->self != hb->self);           /* and one self per context */
    CHECK(hb->flags(hb->self, &held, NULL) == ADF_STRUCT);  /* tc_b never interned "Held" */

    /* the first context's host still answers through the first context */
    flags_and_back = ha->flags(ha->self, &held, NULL);
    CHECK((flags_and_back & ADF_HELD) != 0);

    tyctx_set_host(tca, ha);
    tyctx_set_host(tcb, hb);
    CHECK(tyctx_host(tca) == ha);
    CHECK(tyctx_host(tcb) == hb);

    tyctx_free(tca);
    tyctx_free(tcb);
    intern_free(in_a);
    intern_free(in_b);
}

static void test_layout_ops(Arena *a) {
    Interner *in_a = intern_new();
    Interner *in_b = intern_new();
    TyCtx *tca = tyctx_new(a, in_a);
    TyCtx *tcb = tyctx_new(a, in_b);
    const LayoutTypeOps *oa, *ob;

    tyctx_set_host(tca, adt_host(tca));
    tyctx_set_host(tcb, adt_host(tcb));

    oa = tc_layout_ops(tca);
    CHECK(oa != NULL && oa->cx == tca);

    ob = tc_layout_ops(tcb);
    CHECK(ob != NULL && ob->cx == tcb);
    CHECK(oa != ob);                       /* one table per context */
    CHECK(oa->cx == tca);                  /* asking for b did not rebind a */
    CHECK(oa->kind(oa->cx, ty_prim(tca, P_I32)) == LK_PRIM);
    CHECK_EQ_INT(oa->prim(oa->cx, ty_prim(tca, P_I32)), P_I32);

    tyctx_free(tca);
    tyctx_free(tcb);
    intern_free(in_a);
    intern_free(in_b);
}

int main(void) {
    Arena *a = arena_new();

    test_adt_host(a);
    test_layout_ops(a);

    arena_free(a);
    TEST_MAIN_END()
}
