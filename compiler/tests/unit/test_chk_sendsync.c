/* Unit checks for Send/Sync (spec/concurrency.md §3; Q57):
 *   - every row of tab/sendsync.def through the structural rule engine
 *     (structural Send/Sync, nested types, recursive ADTs, library guards,
 *     Task, dyn bounds, cells/Rc, opt-in `unsafe implement`);
 *   - the M4 GenHooks installation (check_register_gen_hooks) and the
 *     exported sendsync_is_send/sendsync_is_sync predicates;
 *   - sendsync_run E304 at hand-built IN_TASK_START calls: moved child,
 *     captured values, captured shared/exclusive borrows, task result. */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "sirfix.h"
#include "gfix.h"

#include "base/codes.h"
#include "base/diag.h"
#include "base/srcmap.h"
#include "check/sendsync.h"
#include "check/intrin_rules.h"
#include "sema/generics.h"
#include "sema/reqs.h"
#include "sir/intrin.h"

/* ---- mock TyView type helpers ---- */

static SirTy named1(Hb *f, SirTyKind k, const char *name, SirTy arg) {
    SirTy t = HB_wrap(f, k, arg);

    HB_tyof(t)->name = name;
    return t;
}

static SirTy mk_fn(Hb *f, const SirTy *params, uint32_t np, SirTy ret) {
    SirTy t = HB_ty_new(f, STK_FN);
    const HbTy **args = arena_alloc(f->a, (size_t)(np + 1) * sizeof *args);
    uint32_t i;

    for (i = 0; i < np; i++)
        args[i] = (const HbTy *)params[i];
    args[np] = (const HbTy *)ret;
    HB_tyof(t)->args = (const HbTy *const *)args;
    HB_tyof(t)->nargs = np + 1;
    return t;
}

static SirTy named_struct1(Hb *f, const char *name, SirTy fld) {
    SirTy t = HB_struct(f, &fld, 1);

    HB_tyof(t)->name = name;
    return t;
}

static SirTy self_struct(Hb *f) {
    SirTy t = HB_ty_named(f, STK_STRUCT, "Node");
    const HbTy **fs = arena_alloc(f->a, sizeof *fs);

    fs[0] = (const HbTy *)t;
    HB_tyof(t)->fields = (const HbTy *const *)fs;
    HB_tyof(t)->nfields = 1;
    return t;
}

/* ---- structural engine over the mock TyView ---- */

static void test_rows(void) {
    Hb f;
    SirTy ptr, gci, own_i, ref_i, ref_p, mut_i, mut_p, smut_p;
    SirTy sl_i, sl_p, arr_i, arr_p, tup_ok, tup_bad, st_ok, st_bad;
    SirTy en_ok, en_bad, plain, cell_i, cell_p, refl_i, refl_p, rc_i;
    SirTy ref_guard, refmut_guard, mg_i, mg_p, rg_i, wg_i, jmp;
    SirTy task_i, task_p, fn_t, clo, clo_gc, node, lock;
    SirTy gcarr, gc_own;
    HbVariant v1, v2;
    const char *why;

    HB_init(&f);
    ptr = HB_ptr(&f, f.t_i32);
    gci = HB_gc(&f, f.t_i32);
    own_i = HB_own(&f, f.t_i32);
    ref_i = HB_ref(&f, f.t_i32);
    ref_p = HB_ref(&f, ptr);
    mut_i = HB_mut(&f, f.t_i32);
    mut_p = HB_mut(&f, ptr);
    smut_p = HB_slice_mut(&f, ptr);
    sl_i = HB_slice(&f, f.t_i32);
    sl_p = HB_slice(&f, ptr);
    arr_i = HB_array(&f, f.t_i32, 8);
    arr_p = HB_array(&f, ptr, 8);
    {
        SirTy e1[2] = { f.t_i32, f.t_i64 };
        SirTy e2[2] = { f.t_i32, ptr };
        tup_ok = HB_tuple(&f, e1, 2);
        tup_bad = HB_tuple(&f, e2, 2);
    }
    {
        SirTy fs1[2] = { f.t_i32, f.t_i64 };
        SirTy fs2[2] = { f.t_i32, ptr };
        st_ok = HB_struct(&f, fs1, 2);
        st_bad = HB_struct(&f, fs2, 2);
    }
    {
        SirTy f1[1] = { f.t_i32 };
        SirTy f2[1] = { ptr };
        v1 = HB_variant(&f, f1, 1);
        v2 = HB_variant(&f, f2, 1);
        en_ok = HB_enum(&f, &v1, 1);
        en_bad = HB_enum(&f, &v2, 1);
    }
    plain = HB_ty_named(&f, STK_PLAIN_ENUM, "Color");
    cell_i = named1(&f, STK_STRUCT, "Cell", f.t_i32);
    cell_p = named1(&f, STK_STRUCT, "Cell", ptr);
    refl_i = named1(&f, STK_STRUCT, "RefCell", f.t_i32);
    refl_p = named1(&f, STK_STRUCT, "RefCell", ptr);
    rc_i = named1(&f, STK_STRUCT, "Rc", f.t_i32);
    ref_guard = named1(&f, STK_STRUCT, "Ref", f.t_i32);
    refmut_guard = named1(&f, STK_STRUCT, "RefMut", f.t_i32);
    mg_i = named1(&f, STK_STRUCT, "MutexGuard", f.t_i32);
    mg_p = named1(&f, STK_STRUCT, "MutexGuard", ptr);
    rg_i = named1(&f, STK_STRUCT, "ReadGuard", f.t_i32);
    wg_i = named1(&f, STK_STRUCT, "WriteGuard", f.t_i32);
    jmp = HB_ty_named(&f, STK_STRUCT, "JmpBuf");
    task_i = named1(&f, STK_STRUCT, "Task", f.t_i32);
    task_p = named1(&f, STK_STRUCT, "Task", ptr);
    fn_t = mk_fn(&f, NULL, 0, f.t_i32);
    clo = HB_wrap(&f, STK_CLOSURE_OWN, fn_t);
    clo_gc = HB_wrap(&f, STK_CLOSURE_GC, fn_t);
    node = self_struct(&f);
    gcarr = HB_struct(&f, NULL, 0);
    HB_tyof(gcarr)->gc_carrying = true;
    gc_own = HB_gc(&f, own_i);
    lock = named_struct1(&f, "Lock", ptr);

    /* SS_PLAIN / SS_FN_VALUE */
    CHECK(ss_tv_is_send(&f.view, f.t_i32, &why));
    CHECK(ss_tv_is_sync(&f.view, f.t_f64, &why));
    CHECK(ss_tv_is_send(&f.view, f.t_bool, &why));
    CHECK(ss_tv_is_send(&f.view, f.t_char, &why));
    CHECK(ss_tv_is_send(&f.view, f.t_void, &why));
    CHECK(ss_tv_is_send(&f.view, plain, &why));
    CHECK(ss_tv_is_sync(&f.view, plain, &why));
    CHECK(ss_tv_is_send(&f.view, fn_t, &why));
    CHECK(ss_tv_is_sync(&f.view, fn_t, &why));

    /* SS_SHARED_VIEW: ref/slice/str Send/Sync when inner Sync */
    CHECK(ss_tv_is_send(&f.view, ref_i, &why));
    CHECK(ss_tv_is_sync(&f.view, ref_i, &why));
    CHECK(!ss_tv_is_send(&f.view, ref_p, &why));
    CHECK(why != NULL && strstr(why, "ptr") != NULL);
    CHECK(!ss_tv_is_sync(&f.view, ref_p, &why));
    CHECK(ss_tv_is_send(&f.view, sl_i, &why));
    CHECK(!ss_tv_is_send(&f.view, sl_p, &why));
    CHECK(ss_tv_is_send(&f.view, f.t_str, &why));
    CHECK(ss_tv_is_sync(&f.view, f.t_str, &why));

    /* SS_EXCL_VIEW */
    CHECK(ss_tv_is_send(&f.view, mut_i, &why));
    CHECK(ss_tv_is_sync(&f.view, mut_i, &why));
    CHECK(!ss_tv_is_send(&f.view, mut_p, &why));
    CHECK(!ss_tv_is_sync(&f.view, mut_p, &why));
    CHECK(!ss_tv_is_send(&f.view, smut_p, &why));

    /* SS_OWNED_AGG */
    CHECK(ss_tv_is_send(&f.view, own_i, &why));
    CHECK(ss_tv_is_sync(&f.view, own_i, &why));
    CHECK(ss_tv_is_send(&f.view, arr_i, &why));
    CHECK(!ss_tv_is_send(&f.view, arr_p, &why));
    CHECK(ss_tv_is_send(&f.view, tup_ok, &why));
    CHECK(!ss_tv_is_send(&f.view, tup_bad, &why));
    CHECK(ss_tv_is_sync(&f.view, tup_ok, &why));
    CHECK(!ss_tv_is_sync(&f.view, tup_bad, &why));
    CHECK(ss_tv_is_send(&f.view, st_ok, &why));
    CHECK(ss_tv_is_sync(&f.view, st_ok, &why));
    CHECK(!ss_tv_is_send(&f.view, st_bad, &why));
    CHECK(!ss_tv_is_sync(&f.view, st_bad, &why));
    CHECK(ss_tv_is_send(&f.view, en_ok, &why));
    CHECK(!ss_tv_is_send(&f.view, en_bad, &why));

    /* SS_PTR / SS_GC */
    CHECK(!ss_tv_is_send(&f.view, ptr, &why));
    CHECK(why != NULL && strstr(why, "ptr") != NULL);
    CHECK(!ss_tv_is_sync(&f.view, ptr, &why));
    CHECK(!ss_tv_is_send(&f.view, gci, &why));
    CHECK(!ss_tv_is_sync(&f.view, gci, &why));
    CHECK(!ss_tv_is_send(&f.view, gcarr, &why));
    CHECK(!ss_tv_is_send(&f.view, gc_own, &why));
    CHECK(!ss_tv_is_send(&f.view, clo_gc, &why));

    /* SS_CLOSURE (non-GC): captures are checked at the capture site */
    CHECK(ss_tv_is_send(&f.view, clo, &why));
    CHECK(ss_tv_is_sync(&f.view, clo, &why));

    /* SS_TASK */
    CHECK(!ss_tv_is_send(&f.view, task_i, &why));
    CHECK(ss_tv_is_sync(&f.view, task_i, &why));
    CHECK(!ss_tv_is_send(&f.view, task_p, &why));
    CHECK(!ss_tv_is_sync(&f.view, task_p, &why));

    /* SS_CELL: Cell/RefCell Send when T Send, never Sync; Rc never Send */
    CHECK(ss_tv_is_send(&f.view, cell_i, &why));
    CHECK(!ss_tv_is_sync(&f.view, cell_i, &why));
    CHECK(!ss_tv_is_send(&f.view, cell_p, &why));
    CHECK(ss_tv_is_send(&f.view, refl_i, &why));
    CHECK(!ss_tv_is_sync(&f.view, refl_i, &why));
    CHECK(!ss_tv_is_send(&f.view, refl_p, &why));
    CHECK(!ss_tv_is_send(&f.view, rc_i, &why));
    CHECK(why != NULL && strstr(why, "Rc") != NULL);

    /* SS_CELL_GUARD, SS_LOCK_GUARD, SS_JMPBUF */
    CHECK(!ss_tv_is_send(&f.view, ref_guard, &why));
    CHECK(!ss_tv_is_sync(&f.view, ref_guard, &why));
    CHECK(!ss_tv_is_send(&f.view, refmut_guard, &why));
    CHECK(!ss_tv_is_send(&f.view, mg_i, &why));
    CHECK(ss_tv_is_sync(&f.view, mg_i, &why));
    CHECK(!ss_tv_is_sync(&f.view, mg_p, &why));
    CHECK(ss_tv_is_sync(&f.view, rg_i, &why));
    CHECK(ss_tv_is_sync(&f.view, wg_i, &why));
    CHECK(!ss_tv_is_send(&f.view, jmp, &why));
    CHECK(!ss_tv_is_sync(&f.view, jmp, &why));

    /* Nested types: a guard, a Task or a same-row component nested in a
     * struct, tuple or array inherits the component's answer. */
    {
        SirTy st_guard, st_task, st_task_ok, st_guard_ok, arr_guard, tup_guard;
        SirTy ref_own, cell_cell;

        st_guard = HB_struct(&f, &ref_guard, 1);
        CHECK(!ss_tv_is_send(&f.view, st_guard, &why));
        CHECK(!ss_tv_is_sync(&f.view, st_guard, &why));
        st_task = HB_struct(&f, &task_i, 1);
        CHECK(!ss_tv_is_send(&f.view, st_task, &why));
        CHECK(ss_tv_is_sync(&f.view, st_task, &why));
        st_task_ok = HB_struct(&f, &task_p, 1);
        CHECK(!ss_tv_is_sync(&f.view, st_task_ok, &why));
        st_guard_ok = HB_struct(&f, &mg_i, 1);
        CHECK(!ss_tv_is_send(&f.view, st_guard_ok, &why));
        CHECK(ss_tv_is_sync(&f.view, st_guard_ok, &why));
        arr_guard = HB_array(&f, ref_guard, 4);
        CHECK(!ss_tv_is_send(&f.view, arr_guard, &why));
        {
            SirTy te[2] = { f.t_i32, jmp };

            tup_guard = HB_tuple(&f, te, 2);
        }
        CHECK(!ss_tv_is_send(&f.view, tup_guard, &why));
        CHECK(!ss_tv_is_sync(&f.view, tup_guard, &why));
        ref_own = HB_ref(&f, own_i);
        CHECK(ss_tv_is_send(&f.view, ref_own, &why));
        CHECK(ss_tv_is_sync(&f.view, ref_own, &why));
        cell_cell = named1(&f, STK_STRUCT, "Cell", cell_i);
        CHECK(ss_tv_is_send(&f.view, cell_cell, &why));
        CHECK(!ss_tv_is_sync(&f.view, cell_cell, &why));
    }

    /* Recursive ADT: coinductive yes. */
    CHECK(ss_tv_is_send(&f.view, node, &why));
    CHECK(ss_tv_is_sync(&f.view, node, &why));

    /* Trait-object bounds from the printed type. */
    {
        SirTy dsend = HB_ty_named(&f, STK_DYN_OWN, "dyn_own(R + Send)");
        SirTy dsync = HB_ty_named(&f, STK_DYN_OWN, "dyn_own(R + Sync)");
        SirTy dnone = HB_ty_named(&f, STK_DYN_OWN, "dyn_own(R)");
        SirTy dref = HB_ty_named(&f, STK_DYN_REF, "dyn_ref(R + Sync)");
        SirTy dref0 = HB_ty_named(&f, STK_DYN_REF, "dyn_ref(R)");
        SirTy dmut = HB_ty_named(&f, STK_DYN_MUT, "dyn_mut(R + Send)");

        CHECK(ss_tv_is_send(&f.view, dsend, &why));
        CHECK(!ss_tv_is_sync(&f.view, dsend, &why));
        CHECK(ss_tv_is_sync(&f.view, dsync, &why));
        CHECK(!ss_tv_is_send(&f.view, dnone, &why));
        CHECK(ss_tv_is_send(&f.view, dref, &why));
        CHECK(ss_tv_is_sync(&f.view, dref, &why));
        CHECK(!ss_tv_is_send(&f.view, dref0, &why));
        CHECK(ss_tv_is_send(&f.view, dmut, &why));
    }

    /* Explicit `unsafe implement` opt-in overrides the structural opt-out. */
    HB_set_sat(lock, SRQ_SEND, true);
    CHECK(ss_tv_is_send(&f.view, lock, &why));
    CHECK(!ss_tv_is_sync(&f.view, lock, &why));
    HB_set_sat(lock, SRQ_SYNC, true);
    CHECK(ss_tv_is_sync(&f.view, lock, &why));
    /* Explicit implementation propagates through a containing struct and a
     * borrow; an opt-in applies to the exact component, not every raw
     * pointer field. */
    {
        SirTy lock_struct = HB_struct(&f, &lock, 1);
        SirTy ref_lock = HB_ref(&f, lock);
        SirTy ref_ptr = HB_ref(&f, ptr);

        CHECK(ss_tv_is_send(&f.view, lock_struct, &why));
        CHECK(ss_tv_is_sync(&f.view, lock_struct, &why));
        CHECK(ss_tv_is_send(&f.view, ref_lock, &why));
        CHECK(ss_tv_is_sync(&f.view, ref_lock, &why));
        CHECK(!ss_tv_is_send(&f.view, ref_ptr, &why));
    }

    HB_free(&f);
}

/* ---- exported Type predicates and the M4 GenHooks ---- */

static void test_type_api_and_hooks(void) {
    Fx fx;
    FxUnit *u;
    CheckCx cx;
    Decl wrap, lock;
    TyFixDecl *td;
    const Type *i32, *ptr, *wrap_ty, *lock_ty;
    const char *why = NULL;
    ReqId rs, ry;
    FxUnit *cu;

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    i32 = fx_prim(&fx, P_I32);
    ptr = fx_ptr(&fx, i32);
    memset(&cx, 0, sizeof cx);
    cx.tc = fx.tf.tc;
    cx.gen = fx.g;
    cx.diags = fx.tf.diags;

    wrap = fx_adt(&fx, "Wrap", u, 0);
    td = tyfix_find(&fx.tf, wrap);
    tyfix_field(&fx.tf, td, "x", i32);
    wrap_ty = tyfix_adt(&fx.tf, td, NULL, 0);

    lock = fx_adt(&fx, "Lock", u, 0);
    td = tyfix_find(&fx.tf, lock);
    tyfix_field(&fx.tf, td, "p", ptr);
    lock_ty = tyfix_adt(&fx.tf, td, NULL, 0);

    /* The default M4 hook is permissive; after check_register_gen_hooks the
     * structural table answers. */
    CHECK(req_builtin(fx.g, NULL, PR_SEND, ptr));
    check_register_gen_hooks(&cx);
    CHECK(cx.gen == fx.g);
    CHECK(req_builtin(fx.g, NULL, PR_SEND, i32));
    CHECK(!req_builtin(fx.g, NULL, PR_SEND, ptr));
    CHECK(!req_builtin(fx.g, NULL, PR_SYNC, ptr));
    CHECK(req_builtin(fx.g, NULL, PR_SEND, wrap_ty));
    CHECK(req_builtin(fx.g, NULL, PR_SYNC, wrap_ty));

    /* sendsync_is_send/sync over real Type objects. */
    CHECK(sendsync_is_send(&cx, i32, &why));
    CHECK(sendsync_is_sync(&cx, i32, &why));
    CHECK(!sendsync_is_send(&cx, ptr, &why));
    CHECK(why != NULL && why[0] != 0);
    CHECK(!sendsync_is_sync(&cx, ptr, &why));
    CHECK(sendsync_is_send(&cx, wrap_ty, &why));
    CHECK(sendsync_is_sync(&cx, wrap_ty, &why));
    CHECK(!sendsync_is_send(&cx, lock_ty, &why));

    /* Explicit unsafe implement Send(Lock)/Sync(Lock). */
    rs = fx_prelude_req(&fx, PR_SEND, 1);
    ry = fx_prelude_req(&fx, PR_SYNC, 1);
    cu = u;
    fx_sat_unsafe(&fx, rs, cu, &lock_ty, 1);
    fx_sat_unsafe(&fx, ry, cu, &lock_ty, 1);
    CHECK(sendsync_is_send(&cx, lock_ty, &why));
    CHECK(sendsync_is_sync(&cx, lock_ty, &why));
    CHECK(req_builtin(fx.g, NULL, PR_SEND, lock_ty));
    CHECK(!req_builtin(fx.g, NULL, PR_SEND, ptr));

    fx_free(&fx);
}

/* ---- sendsync_run over hand-built SIR ---- */

typedef struct Fix {
    Hb f;
    SrcMap *sm;
    Diags *d;
    CheckCx cx;
} Fix;

static void fix_open(Fix *x) {
    static const char text[] = "l1\nl2\nl3\nl4\nl5\n";

    memset(x, 0, sizeof *x);
    HB_init(&x->f);
    x->sm = srcmap_new();
    x->f.at.file = srcmap_add(x->sm, "ss.craft", text, strlen(text));
    x->f.at.off = 0;
    x->d = diags_new(x->sm);
    HB_cx(&x->f, &x->cx, x->d);
}

static void fix_close(Fix *x) {
    diags_free(x->d);
    srcmap_free(x->sm);
    HB_free(&x->f);
}

static unsigned count_sub(const char *s, const char *sub) {
    unsigned n = 0;

    if (!s || !sub || !sub[0])
        return 0;
    while ((s = strstr(s, sub)) != NULL) {
        n++;
        s += strlen(sub);
    }
    return n;
}

static unsigned e304_count(Fix *x) {
    char *buf = NULL;
    size_t len = 0;
    FILE *ms = open_memstream(&buf, &len);
    unsigned n;

    diags_print(x->d, ms, true);
    fclose(ms);
    n = count_sub(buf, "\"code\":\"E304\"");
    free(buf);
    return n;
}

/* One IN_TASK_START call: TOKEN (scope token), CHILD (closure/value), and
 * N captures from CAPS.  Returns the error count of sendsync_run. */
static int run_task(Fix *x, SirTy child_ty, const SirTy *caps, uint32_t ncaps,
                    SirTy dest_ty) {
    SirBody *b;
    SirLocal tok, child, task;
    SirBlock b0, b1;
    SirOperand *args;
    uint32_t i, nargs = 2 + ncaps;
    int rc;

    b = HB_body(&x->f, "task_body");
    tok = HB_local(&x->f, b, x->f.t_i32, "tok", LF_TEMP);
    child = HB_local(&x->f, b, child_ty, "child", LF_VAR);
    task = HB_local(&x->f, b, dest_ty, "task", LF_VAR);
    b0 = HB_block(b);
    b1 = HB_block(b);
    b->entry = b0;
    args = (SirOperand *)xmalloc((size_t)nargs * sizeof *args);
    args[0] = HB_op_copy(&x->f, b, tok);
    args[1] = HB_op_copy(&x->f, b, child);
    for (i = 0; i < ncaps; i++) {
        SirLocal l = HB_local(&x->f, b, caps[i], "cap", LF_VAR);

        args[2 + i] = HB_op_copy(&x->f, b, l);
    }
    HB_term(b, b0, HB_intrin_call(&x->f, IN_TASK_START, args, nargs,
                                  HB_place(&x->f, b, task), b1, NULL, 0));
    HB_term(b, b1, HB_return(&x->f));
    HB_finish(b);
    rc = sendsync_run(&x->cx, b);
    free(args);
    return rc;
}

static void test_run_e304(void) {
    Fix x;
    SirTy ptr, ref_i, ref_p, mut_i, mut_p, struct_p, fn_ret_ptr, clo_ptr;
    SirTy task_ptr, lock, fr[2];
    const char *why = NULL;

    fix_open(&x);
    ptr = HB_ptr(&x.f, x.f.t_i32);
    ref_i = HB_ref(&x.f, x.f.t_i32);
    ref_p = HB_ref(&x.f, ptr);
    mut_i = HB_mut(&x.f, x.f.t_i32);
    mut_p = HB_mut(&x.f, ptr);
    fr[0] = x.f.t_i32;
    fr[1] = ptr;
    struct_p = HB_struct(&x.f, fr, 2);
    fn_ret_ptr = mk_fn(&x.f, NULL, 0, ptr);
    clo_ptr = HB_wrap(&x.f, STK_CLOSURE_REF, fn_ret_ptr);
    task_ptr = named1(&x.f, STK_STRUCT, "Task", ptr);
    lock = named_struct1(&x.f, "Lock", ptr);

    /* Valid captures: copy values, shared ref(i32), exclusive mut(i32),
     * a non-GC closure with i32 result. */
    {
        SirTy caps[3] = { x.f.t_i32, ref_i, mut_i };

        CHECK_EQ_INT(run_task(&x, x.f.t_i32, caps, 3, x.f.t_i32), 0);
    }
    CHECK_EQ_INT(e304_count(&x), 0);
    fix_close(&x);

    /* Value capture is not Send (ptr). */
    fix_open(&x);
    ptr = HB_ptr(&x.f, x.f.t_i32);
    {
        SirTy caps[1] = { ptr };

        CHECK_EQ_INT(run_task(&x, x.f.t_i32, caps, 1, x.f.t_i32), 1);
    }
    CHECK_EQ_INT(e304_count(&x), 1);
    fix_close(&x);

    /* Shared borrow capture requires Sync(inner): ref(ptr) fails. */
    fix_open(&x);
    ptr = HB_ptr(&x.f, x.f.t_i32);
    ref_p = HB_ref(&x.f, ptr);
    {
        SirTy caps[1] = { ref_p };

        CHECK_EQ_INT(run_task(&x, x.f.t_i32, caps, 1, x.f.t_i32), 1);
    }
    CHECK_EQ_INT(e304_count(&x), 1);
    fix_close(&x);

    /* Exclusive borrow capture requires Send(inner): mut(ptr) fails. */
    fix_open(&x);
    ptr = HB_ptr(&x.f, x.f.t_i32);
    mut_p = HB_mut(&x.f, ptr);
    {
        SirTy caps[1] = { mut_p };

        CHECK_EQ_INT(run_task(&x, x.f.t_i32, caps, 1, x.f.t_i32), 1);
    }
    CHECK_EQ_INT(e304_count(&x), 1);
    fix_close(&x);

    /* Nested type: struct holding ptr is not Send. */
    fix_open(&x);
    ptr = HB_ptr(&x.f, x.f.t_i32);
    fr[0] = x.f.t_i32;
    fr[1] = ptr;
    struct_p = HB_struct(&x.f, fr, 2);
    {
        SirTy caps[1] = { struct_p };

        CHECK_EQ_INT(run_task(&x, x.f.t_i32, caps, 1, x.f.t_i32), 1);
    }
    CHECK_EQ_INT(e304_count(&x), 1);
    fix_close(&x);

    /* Task result type from the child closure is not Send. */
    fix_open(&x);
    ptr = HB_ptr(&x.f, x.f.t_i32);
    fn_ret_ptr = mk_fn(&x.f, NULL, 0, ptr);
    clo_ptr = HB_wrap(&x.f, STK_CLOSURE_REF, fn_ret_ptr);
    CHECK_EQ_INT(run_task(&x, clo_ptr, NULL, 0, x.f.t_i32), 1);
    CHECK_EQ_INT(e304_count(&x), 1);
    fix_close(&x);

    /* Task result type from Task(s, R) destination is not Send. */
    fix_open(&x);
    ptr = HB_ptr(&x.f, x.f.t_i32);
    task_ptr = named1(&x.f, STK_STRUCT, "Task", ptr);
    CHECK_EQ_INT(run_task(&x, x.f.t_i32, NULL, 0, task_ptr), 1);
    CHECK_EQ_INT(e304_count(&x), 1);
    fix_close(&x);

    /* Child moved value: GC closure is not Send. */
    fix_open(&x);
    {
        SirTy fn = mk_fn(&x.f, NULL, 0, x.f.t_i32);
        SirTy gcclo = HB_wrap(&x.f, STK_CLOSURE_GC, fn);

        CHECK_EQ_INT(run_task(&x, gcclo, NULL, 0, x.f.t_i32), 1);
    }
    CHECK_EQ_INT(e304_count(&x), 1);
    fix_close(&x);

    /* Explicit `unsafe implement Send/Lock` opts the capture in. */
    fix_open(&x);
    ptr = HB_ptr(&x.f, x.f.t_i32);
    lock = named_struct1(&x.f, "Lock", ptr);
    HB_set_sat(lock, SRQ_SEND, true);
    {
        SirTy caps[1] = { lock };

        CHECK_EQ_INT(run_task(&x, x.f.t_i32, caps, 1, x.f.t_i32), 0);
    }
    CHECK_EQ_INT(e304_count(&x), 0);
    fix_close(&x);

    /* Several violations in one task call are each reported (two bad
     * captures and a non-Send result). */
    fix_open(&x);
    ptr = HB_ptr(&x.f, x.f.t_i32);
    mut_p = HB_mut(&x.f, ptr);
    fn_ret_ptr = mk_fn(&x.f, NULL, 0, ptr);
    clo_ptr = HB_wrap(&x.f, STK_CLOSURE_REF, fn_ret_ptr);
    {
        SirTy caps[2] = { ptr, mut_p };

        CHECK_EQ_INT(run_task(&x, clo_ptr, caps, 2, x.f.t_i32), 3);
    }
    CHECK_EQ_INT(e304_count(&x), 3);
    fix_close(&x);

    (void)why;
}

int main(void) {
    test_rows();
    test_type_api_and_hooks();
    test_run_e304();
    TEST_MAIN_END();
}
