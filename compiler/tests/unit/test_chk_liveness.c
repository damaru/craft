/* M5c c19/c12 unit checks: backward use-live and drop-live liveness
 * (src/check/liveness.c) and the drop-live leaf rule of the Drop-Check Rule
 * (src/check/dropck.c).  Covers loops, branch joins, defs kill, projected
 * uses, drop-live distinct from use-live, and leaf borrows not drop-live. */

#include <string.h>

#include "harness.h"
#include "sirfix.h"
#include "arena.h"
#include "intern.h"
#include "sema/types.h"
#include "check/liveness.h"
#include "check/region.h"

/* drop_slots has no shared header declaration yet (c12 exposes it to c30). */
struct GenCtx;
struct Env;
uint32_t drop_slots(TyCtx *tc, struct GenCtx *g, const struct Env *env,
                    const Type *t, uint8_t *mask, uint32_t cap);

static SirTy slot_ty(Hb *f, const char *name, SirTyKind kind,
                     const uint8_t *dropmask, uint32_t n) {
    SirTy t = HB_ty_named(f, kind, name);
    SirSlot *slots = n ? (SirSlot *)arena_alloc(f->a, (size_t)n * sizeof *slots)
                       : NULL;
    uint32_t i;

    for (i = 0; i < n; i++)
        slots[i] = HB_slot((uint8_t)SRK_ELIDED, (uint8_t)SV_CO, 0);
    HB_set_slots(f, t, slots, n, dropmask);
    return t;
}

static void test_projected_destination_uses(void) {
    Hb f;
    SirBody *body;
    SirLocal arr, idx;
    SirBlock b0;
    Live *lv;

    HB_init(&f);
    body = HB_body(&f, "proj");
    arr = HB_local(&f, body, f.t_i32, "arr", LF_VAR);
    idx = HB_local(&f, body, f.t_i32, "idx", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    /* P0: arr = 0; P1: idx = 0; P2: arr[idx] = 0; P3: return. */
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, arr),
                                   HB_rv_use(&f, f.t_i32, HB_op_const(f.t_i32)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, idx),
                                   HB_rv_use(&f, f.t_i32, HB_op_const(f.t_i32)), 0));
    HB_stmt(body, b0, HB_st_assign(&f,
                                   HB_index(&f, body, HB_place(&f, body, arr), idx,
                                            f.t_i32),
                                   HB_rv_use(&f, f.t_i32, HB_op_const(f.t_i32)), 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    lv = live_compute(body);
    CHECK(lv != NULL);
    if (lv) {
        CHECK_EQ_INT(lv->npoints, 4);
        CHECK(!live_use_at(lv, 0, arr));    /* defined at P0 */
        CHECK(live_use_at(lv, 1, arr));
        CHECK(live_use_at(lv, 2, arr));
        CHECK(!live_use_at(lv, 3, arr));
        CHECK(!live_use_at(lv, 0, idx));
        CHECK(!live_use_at(lv, 1, idx));    /* defined at P1 */
        CHECK(live_use_at(lv, 2, idx));     /* index key read */
        CHECK(!live_use_at(lv, 3, idx));
        CHECK(!live_use_in(lv, b0, arr));
        CHECK(!live_use_out(lv, b0, arr));
    }
    HB_free(&f);
}

static void test_free_consume_storage(void) {
    Hb f;
    SirBody *body;
    SirTy own;
    SirLocal x, z, y;
    SirBlock b0;
    Live *lv;

    HB_init(&f);
    own = HB_own(&f, f.t_i32);
    body = HB_body(&f, "ops");
    x = HB_local(&f, body, own, "x", LF_VAR);
    z = HB_local(&f, body, own, "z", LF_VAR);
    y = HB_local(&f, body, f.t_i32, "y", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    /* P0: x = const; P1: free x; P2: z = const; P3: consume z;
       P4: storage-live y; P5: y = const; P6: y used; P7: storage-dead y;
       P8: return. */
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, x),
                                   HB_rv_use(&f, own, HB_op_const(own)), 0));
    HB_stmt(body, b0, HB_st_free(&f, HB_place(&f, body, x), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, z),
                                   HB_rv_use(&f, own, HB_op_const(own)), 0));
    HB_stmt(body, b0, HB_st_consume(&f, HB_place(&f, body, z), 0));
    HB_stmt(body, b0, HB_st_storage(&f, y, true, 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, y),
                                   HB_rv_use(&f, f.t_i32, HB_op_const(f.t_i32)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, z),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, y)), 0));
    HB_stmt(body, b0, HB_st_storage(&f, y, false, 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    lv = live_compute(body);
    CHECK(lv != NULL);
    if (lv) {
        CHECK(!live_use_at(lv, 0, x));
        CHECK(live_use_at(lv, 1, x));       /* free reads x */
        CHECK(!live_use_at(lv, 2, x));
        CHECK(!live_drop_at(lv, 1, x));     /* free is not a drop */
        CHECK(!live_use_at(lv, 2, z));
        CHECK(live_use_at(lv, 3, z));       /* consume reads z */
        CHECK(!live_use_at(lv, 4, z));
        /* y: storage-live/assign/storage-dead; only the use at P6 is live. */
        CHECK(!live_use_at(lv, 4, y));
        CHECK(!live_use_at(lv, 5, y));      /* assignment defines y */
        CHECK(live_use_at(lv, 6, y));
        CHECK(!live_use_at(lv, 7, y));
        CHECK(!live_use_at(lv, 8, y));
        CHECK_EQ_INT(bits_count(live_pt_drop_set(lv, 6)), 0);
    }
    HB_free(&f);
}

static void test_branch_join(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal r, y;
    SirBlock b0, b1, b2, b3;
    SirCase cs[1];
    Live *lv;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, 1);
    body = HB_body(&f, "branch");
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    y = HB_local(&f, body, f.t_i32, "y", LF_VAR);
    b0 = HB_block(body);
    b1 = HB_block(body);
    b2 = HB_block(body);
    b3 = HB_block(body);
    body->entry = b0;
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_use(&f, ref_ty, HB_op_const(ref_ty)), 0));
    cs[0].value = 0;
    cs[0].target = b1;
    HB_term(body, b0, HB_switch(&f, HB_op_const(f.t_bool), cs, 1, b2,
                                SW_IF, SIR_NONE, SIR_NONE, SIR_NONE));
    HB_stmt(body, b1, HB_st_assign(&f, HB_place(&f, body, y),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    HB_term(body, b1, HB_goto(&f, b3));
    HB_stmt(body, b2, HB_st_assign(&f, HB_place(&f, body, y),
                                   HB_rv_use(&f, f.t_i32, HB_op_const(f.t_i32)), 0));
    HB_term(body, b2, HB_goto(&f, b3));
    HB_term(body, b3, HB_return(&f));
    HB_finish(body);

    lv = live_compute(body);
    CHECK(lv != NULL);
    if (lv) {
        /* Points: B0 P0,P1; B1 P2,P3; B2 P4,P5; B3 P6. */
        CHECK(!live_use_at(lv, 0, r));
        CHECK(live_use_at(lv, 1, r));
        CHECK(live_use_in(lv, b1, r));
        CHECK(live_use_at(lv, 2, r));
        CHECK(!live_use_at(lv, 3, r));
        CHECK(!live_use_in(lv, b2, r));
        CHECK(!live_use_at(lv, 4, r));
        CHECK(!live_use_in(lv, b3, r));
        CHECK(live_use_out(lv, b0, r));
    }
    HB_free(&f);
}

static void test_loops(void) {
    Hb f;
    SirBody *body;
    SirTy ref_ty;
    SirLocal r, y;
    SirBlock b0, b1, b2;
    SirCase cs[1];
    Live *lv;

    HB_init(&f);
    ref_ty = slot_ty(&f, "ref", STK_REF, NULL, 1);

    /* Loop where r is defined before the header and used in the body. */
    body = HB_body(&f, "loop_keep");
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    y = HB_local(&f, body, f.t_i32, "y", LF_VAR);
    b0 = HB_block(body);
    b1 = HB_block(body);
    b2 = HB_block(body);
    body->entry = b0;
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_use(&f, ref_ty, HB_op_const(ref_ty)), 0));
    HB_term(body, b0, HB_goto(&f, b1));
    HB_stmt(body, b1, HB_st_assign(&f, HB_place(&f, body, y),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    cs[0].value = 0;
    cs[0].target = b1;
    HB_term(body, b1, HB_switch(&f, HB_op_const(f.t_bool), cs, 1, b2,
                                SW_WHILE, SIR_NONE, SIR_NONE, SIR_NONE));
    HB_term(body, b2, HB_return(&f));
    HB_finish(body);

    lv = live_compute(body);
    CHECK(lv != NULL);
    if (lv) {
        CHECK(!live_use_at(lv, 0, r));
        CHECK(live_use_at(lv, 1, r));
        CHECK(live_use_at(lv, 2, r));
        CHECK(live_use_at(lv, 3, r));       /* back-edge carries r */
        CHECK(!live_use_in(lv, b0, r));
        CHECK(live_use_out(lv, b0, r));
        CHECK(live_use_in(lv, b1, r));
        CHECK(live_use_out(lv, b1, r));
        CHECK(!live_use_in(lv, b2, r));
        CHECK(!live_use_at(lv, 4, r));
    }

    /* Loop where the header reassigns r: the definition kills liveness at
       the back-edge, so only the body's use point sees r live. */
    body = HB_body(&f, "loop_def");
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    y = HB_local(&f, body, f.t_i32, "y", LF_VAR);
    b0 = HB_block(body);
    b1 = HB_block(body);
    b2 = HB_block(body);
    body->entry = b0;
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_use(&f, ref_ty, HB_op_const(ref_ty)), 0));
    HB_term(body, b0, HB_goto(&f, b1));
    HB_stmt(body, b1, HB_st_assign(&f, HB_place(&f, body, r),
                                   HB_rv_use(&f, ref_ty, HB_op_const(ref_ty)), 0));
    HB_stmt(body, b1, HB_st_assign(&f, HB_place(&f, body, y),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, r)), 0));
    cs[0].value = 0;
    cs[0].target = b1;
    HB_term(body, b1, HB_switch(&f, HB_op_const(f.t_bool), cs, 1, b2,
                                SW_WHILE, SIR_NONE, SIR_NONE, SIR_NONE));
    HB_term(body, b2, HB_return(&f));
    HB_finish(body);

    lv = live_compute(body);
    CHECK(lv != NULL);
    if (lv) {
        /* Points: B0 P0,P1; B1 P2(def),P3(use),P4(term); B2 P5. */
        CHECK(!live_use_at(lv, 0, r));
        CHECK(!live_use_at(lv, 1, r));
        CHECK(!live_use_at(lv, 2, r));
        CHECK(live_use_at(lv, 3, r));
        CHECK(!live_use_at(lv, 4, r));
        CHECK(!live_use_in(lv, b1, r));
        CHECK(!live_use_out(lv, b1, r));
    }
    HB_free(&f);
}

static void test_drop_live_and_projection(void) {
    Hb f;
    SirBody *body;
    SirTy guard_ty, ref_ty;
    uint8_t dm_guard[2] = { 1, 0 };
    uint8_t dm_ref[1] = { 0 };
    SirLocal x, z, y, r;
    SirBlock b0;
    Live *lv;

    HB_init(&f);
    guard_ty = slot_ty(&f, "Guard", STK_STRUCT, dm_guard, 2);
    ref_ty = slot_ty(&f, "Ref", STK_REF, dm_ref, 1);
    body = HB_body(&f, "drop");
    x = HB_local(&f, body, guard_ty, "x", LF_VAR);
    z = HB_local(&f, body, guard_ty, "z", LF_VAR);
    y = HB_local(&f, body, f.t_i32, "y", LF_VAR);
    r = HB_local(&f, body, ref_ty, "r", LF_VAR);
    b0 = HB_block(body);
    body->entry = b0;
    /* P0: x = const; P1: z = const; P2: y = copy x; P3: drop x;
       P4: drop z.f0; P5: r = &x? no: r used? keep r untracked; P5: return. */
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, x),
                                   HB_rv_use(&f, guard_ty, HB_op_const(guard_ty)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, z),
                                   HB_rv_use(&f, guard_ty, HB_op_const(guard_ty)), 0));
    HB_stmt(body, b0, HB_st_assign(&f, HB_place(&f, body, y),
                                   HB_rv_use(&f, f.t_i32, HB_op_copy(&f, body, x)), 0));
    HB_stmt(body, b0, HB_st_drop(&f, HB_place(&f, body, x), DROP_SCOPE, 0));
    HB_stmt(body, b0, HB_st_drop(&f,
                                 HB_field(&f, body, HB_place(&f, body, z), 0, guard_ty),
                                 DROP_UNBOUND, 0));
    HB_term(body, b0, HB_return(&f));
    HB_finish(body);

    lv = live_compute(body);
    CHECK(lv != NULL);
    if (lv) {
        /* x: use at P2, drop at P3; P1 is live before the use; defs kill. */
        CHECK(!live_use_at(lv, 0, x));
        CHECK(live_use_at(lv, 1, x));
        CHECK(live_use_at(lv, 2, x));
        CHECK(!live_use_at(lv, 3, x));      /* drop is not a value use */
        CHECK(!live_drop_at(lv, 0, x));
        CHECK(live_drop_at(lv, 1, x));
        CHECK(live_drop_at(lv, 2, x));
        CHECK(live_drop_at(lv, 3, x));
        CHECK(!live_drop_at(lv, 4, x));
        /* z: only drop-live from the projected drop at P4. */
        CHECK(!live_use_at(lv, 1, z));
        CHECK(!live_drop_at(lv, 0, z));
        CHECK(!live_drop_at(lv, 1, z));     /* definition at P1 kills */
        CHECK(live_drop_at(lv, 2, z));
        CHECK(live_drop_at(lv, 3, z));
        CHECK(live_drop_at(lv, 4, z));
        CHECK(!live_drop_at(lv, 5, z));
        /* r is unused. */
        CHECK(!live_use_at(lv, 2, r));
        CHECK_EQ_INT(bits_count(live_pt_use_set(lv, 2)), 1);
    }
    HB_free(&f);
}

static void test_dropck_leaf_borrows(void) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    TyCtx *tc = tyctx_new(a, in);
    const Region *re = region_elided(tc);
    const Type *i32 = ty_prim(tc, P_I32);
    const Type *ri = ty_ref(tc, re, i32);
    const Type *ownri, *owni;
    uint8_t mask[4];
    uint32_t n;

    memset(mask, 0x7f, sizeof mask);
    n = drop_slots(tc, NULL, NULL, ri, mask, 4);
    CHECK_EQ_INT(n, 1);
    CHECK_EQ_INT(mask[0], 0);               /* a leaf ref uses no lifetime */

    ownri = ty_own(tc, ri);
    memset(mask, 0x7f, sizeof mask);
    n = drop_slots(tc, NULL, NULL, ownri, mask, 4);
    CHECK_EQ_INT(n, 1);
    CHECK_EQ_INT(mask[0], 0);               /* own(T): may_dangle(T) */

    owni = ty_own(tc, i32);
    memset(mask, 0x7f, sizeof mask);
    n = drop_slots(tc, NULL, NULL, owni, mask, 4);
    CHECK_EQ_INT(n, 0);

    tyctx_free(tc);
    intern_free(in);
    arena_free(a);
}

int main(void) {
    test_projected_destination_uses();
    test_free_consume_storage();
    test_branch_join();
    test_loops();
    test_drop_live_and_projection();
    test_dropck_leaf_borrows();
    TEST_MAIN_END();
}
