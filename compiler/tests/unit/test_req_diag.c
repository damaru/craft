#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>

#include "gfix.h"

/* M4a A32: the golden text of the protocol-table diagnostics (diag_req.c,
   A14, rules.md H.4 step 3, H.7, Requirement 31).

   E505 has three shapes: no implementation, a candidate whose `where` clause
   failed (naming the clause and the candidate) and a cycle (naming the chain).
   E506 names the protocol, the unified argument tuple and both implementations
   with their units; E507 names the two legal places.  A unit is spelled by
   GenHost.unit_name; the fallback describes the place by the declaration that
   defines it.  Every message carries the code from base/codes.h and a note
   span, which is what M0's `diag_note` contract asks for. */

static char *render(Diags *d) {
    char *buf = NULL;
    size_t len = 0;
    FILE *f = open_memstream(&buf, &len);

    diags_print(d, f, false);
    fclose(f);
    return buf;
}

/* Show(Vec(i32)) with no implementation at all. */
static void e505_no_satisfaction(void) {
    Fx fx;
    FxUnit *u, *v;
    Decl vec, show;
    ReqId rshow;
    const Type *arg[1];
    Resolution res;
    char *s;

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    v = fx_unit(&fx, "std/vec.craft");
    vec = fx_adt(&fx, "Vec", v, 1);
    show = fx_decl(&fx, "Show", u, DC_REQ, 1);
    rshow = fx_req_decl(&fx, show, u, 1, NULL, 0);

    arg[0] = fx_ty(&fx, vec, fx_prim(&fx, P_I32));
    res = req_resolve(fx.g, NULL, rshow, arg, 1, RM_STRICT);
    CHECK_EQ_INT(diag_unsat(fx.g, fx.tf.at, &res, rshow, arg, 1,
                            "required by the `where` clause of `print`"), 1);
    s = render(fx.tf.diags);
    CHECK_EQ_STR(s, "t.craft:1:1: error: E505: no implementation of Show(Vec(i32))\n"
                    "  t.craft:1:1: note: required by the `where` clause of `print`\n");
    free(s);
    fx_free(&fx);
}

/* A candidate whose `where` clause fails. */
static void e505_where_failed(void) {
    Fx fx;
    FxUnit *u;
    Decl vec, show, sd;
    ReqId rshow;
    const Type *t, *arg[1];
    Resolution res;
    char *s;
    FxWhere wh[1];

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    vec = fx_adt(&fx, "Vec", u, 1);
    show = fx_decl(&fx, "Show", u, DC_REQ, 1);
    rshow = fx_req_decl(&fx, show, u, 1, NULL, 0);

    /* implement(T: type) Show(Vec(T)) where Show(T) */
    sd = fx_sat_decl(&fx, u, 1);
    t = fx_param(&fx, sd, 0);
    wh[0] = fx_where(&fx, rshow, t, NULL);
    CHECK(coh_add(fx.g, fx_sat_rec(&fx, sd, rshow, u,
                                   (const Type *[]){ fx_ty(&fx, vec, t) }, 1, wh, 1)) == 0);

    arg[0] = fx_ty(&fx, vec, fx_prim(&fx, P_U8));
    res = req_resolve(fx.g, NULL, rshow, arg, 1, RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_WHERE_FAILED);
    CHECK_EQ_INT(diag_unsat(fx.g, fx.tf.at, &res, rshow, arg, 1, NULL), 1);
    s = render(fx.tf.diags);
    CHECK_EQ_STR(s,
                 "t.craft:1:1: error: E505: no implementation of Show(Vec(u8))\n"
                 "  t.craft:1:1: note: the `where` clause `Show(u8)` is not implemented\n"
                 "  t.craft:1:1: note: the candidate implementation of Show(Vec(T0))\n");
    free(s);
    fx_free(&fx);
}

/* A cycle: the chain is listed, then the tuple that came round again. */
static void e505_cycle(void) {
    Fx fx;
    FxUnit *u;
    Decl l, vec, show, ga, gb;
    ReqId rshow;
    const Type *ta, *tb, *arg[1];
    Resolution res;
    char *s;
    FxWhere wa[1], wb[1];

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    l = fx_adt(&fx, "L", u, 1);
    vec = fx_adt(&fx, "Vec", u, 1);
    show = fx_decl(&fx, "Show", u, DC_REQ, 1);
    rshow = fx_req_decl(&fx, show, u, 1, NULL, 0);

    ga = fx_sat_decl(&fx, u, 1);
    gb = fx_sat_decl(&fx, u, 1);
    ta = fx_param(&fx, ga, 0);
    tb = fx_param(&fx, gb, 0);
    wa[0] = fx_where(&fx, rshow, fx_ty(&fx, vec, ta), NULL);
    wb[0] = fx_where(&fx, rshow, fx_ty(&fx, l, tb), NULL);
    CHECK(coh_add(fx.g, fx_sat_rec(&fx, ga, rshow, u,
                                   (const Type *[]){ fx_ty(&fx, l, ta) }, 1, wa, 1)) == 0);
    CHECK(coh_add(fx.g, fx_sat_rec(&fx, gb, rshow, u,
                                   (const Type *[]){ fx_ty(&fx, vec, tb) }, 1, wb, 1)) == 0);

    arg[0] = fx_ty(&fx, l, fx_prim(&fx, P_I32));
    res = req_resolve(fx.g, NULL, rshow, arg, 1, RM_STRICT);
    CHECK_EQ_INT(res.kind, RES_CYCLE);
    CHECK_EQ_INT(diag_unsat(fx.g, fx.tf.at, &res, rshow, arg, 1, NULL), 1);
    s = render(fx.tf.diags);
    CHECK_EQ_STR(s,
                 "t.craft:1:1: error: E505: no implementation of Show(L(i32)): the resolution is "
                 "cyclic\n"
                 "  t.craft:1:1: note: requires Show(Vec(i32))\n"
                 "  t.craft:1:1: note: reaches Show(L(i32)) again\n");
    free(s);
    fx_free(&fx);
}

/* Two implementations of one protocol that overlap. */
static void e506(void) {
    Fx fx;
    FxUnit *u, *v;
    Decl point, show, s1, s2;
    ReqId rshow;
    const Type *arg[1], **tup = NULL;
    char *s;

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    v = fx_unit(&fx, "std/vec.craft");
    point = fx_adt(&fx, "Point", u, 0);
    show = fx_decl(&fx, "Show", u, DC_REQ, 1);
    rshow = fx_req_decl(&fx, show, u, 1, NULL, 0);
    arg[0] = fx_ty0(&fx, point);

    s1 = fx_sat_decl(&fx, u, 0);
    s2 = fx_sat_decl(&fx, v, 0);
    {
        SatId i1 = fx_sat_add(&fx, fx_sat_rec(&fx, s1, rshow, u, arg, 1, NULL, 0));
        SatId i2 = fx_sat_add(&fx, fx_sat_rec(&fx, s2, rshow, v, arg, 1, NULL, 0));

        CHECK(sat_overlap(fx.g, sat_get(fx.g, i1), sat_get(fx.g, i2), &tup));
        CHECK_EQ_INT(diag_overlap(fx.g, sat_get(fx.g, i1), sat_get(fx.g, i2), tup, 1), 1);
    }
    s = render(fx.tf.diags);
    CHECK_EQ_STR(s, "t.craft:1:1: error: E506: implementations of `Show` overlap on (Point)\n"
                    "  t.craft:1:1: note: first implementation of Show(Point) in unit `user.craft`\n"
                    "  t.craft:1:1: note: second implementation of Show(Point) in unit `std/vec.craft`\n");
    free(s);
    fx_free(&fx);
}

/* An implementation written in neither of the two legal places. */
static void e507(void) {
    Fx fx;
    FxUnit *u, *v, *other;
    Decl vec, point, show;
    ReqId rshow;
    const Type *arg[1];
    char *s;

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    v = fx_unit(&fx, "std/vec.craft");
    other = fx_unit(&fx, "other.craft");
    point = fx_adt(&fx, "Point", u, 0);
    vec = fx_adt(&fx, "Vec", v, 1);
    show = fx_decl(&fx, "Show", u, DC_REQ, 1);
    rshow = fx_req_decl(&fx, show, u, 1, NULL, 0);

    arg[0] = fx_ty(&fx, vec, fx_ty0(&fx, point));
    CHECK(orphan_place(fx.g, fx_sat_rec(&fx, fx_sat_decl(&fx, other, 0), rshow, other,
                                        arg, 1, NULL, 0)) == PLACE_BAD);
    CHECK_EQ_INT(coh_add(fx.g, fx_sat_rec(&fx, fx_sat_decl(&fx, other, 0), rshow, other,
                                         arg, 1, NULL, 0)), 1);
    s = render(fx.tf.diags);
    CHECK_EQ_STR(s,
                 "t.craft:1:1: error: E507: an implementation of Show(Vec(Point)) belongs in the "
                 "unit that declares the protocol `Show` or the unit that declares the "
                 "head type of its first argument\n"
                 "  t.craft:1:1: note: `Show` is declared in unit `user.craft`\n"
                 "  t.craft:1:1: note: the head type of `Vec(Point)` is `Vec`, declared in unit "
                 "`std/vec.craft`\n");
    free(s);
    fx_free(&fx);
}

/* An implementation the compiler provides, and a plain `implement Send`. */
static void e506_provided(void) {
    Fx fx;
    FxUnit *u;
    Decl point;
    ReqId rcopy, rsend;
    const Type *arg[1];
    char *s;

    fx_new(&fx);
    u = fx_unit(&fx, "user.craft");
    point = fx_adt(&fx, "Point", u, 0);
    rcopy = fx_prelude_req(&fx, PR_COPY, 1);
    rsend = fx_prelude_req(&fx, PR_SEND, 1);
    arg[0] = fx_ty0(&fx, point);

    CHECK_EQ_INT(coh_add(fx.g, fx_sat_rec(&fx, fx_sat_decl(&fx, u, 0), rcopy, u,
                                         arg, 1, NULL, 0)), 1);
    CHECK_EQ_INT(coh_add(fx.g, fx_sat_rec(&fx, fx_sat_decl(&fx, u, 0), rsend, u,
                                         arg, 1, NULL, 0)), 1);
    s = render(fx.tf.diags);
    CHECK_EQ_STR(s,
                 "t.craft:1:1: error: E506: `implement` may not be written for Copy(Point) in unit "
                 "`user.craft`\n"
                 "  t.craft:1:1: note: the compiler provides this answer for every type it applies "
                 "to, so no `implement` may be written for it\n"
                 "t.craft:1:1: error: E506: `implement` may not be written for Send(Point) in unit "
                 "`user.craft`\n"
                 "  t.craft:1:1: note: thread safety is answered structurally; write `unsafe "
                 "implement` to assert it for a type the table cannot prove\n");
    free(s);
    fx_free(&fx);
}

int main(void) {
    e505_no_satisfaction();
    e505_where_failed();
    e505_cycle();
    e506();
    e507();
    e506_provided();
    TEST_MAIN_END();
}
