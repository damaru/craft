/* Unit tests for the M5d goto/label builder (src/sir/build_goto.c):
 * forward and backward jumps, the E403 rules with the scope table
 * (spec/language.md §8.6), SI-065 (forward `goto` over a `defer` of the
 * label's block), leaving scopes (drops, defer copies and storage-dead on
 * the exit edge) and the coordination with labelled loops (build_loop.c). */

#include "harness.h"
#include "sirfix.h"

#include "base/diag.h"
#include "base/srcmap.h"
#include "sema/hir.h"
#include "sir/sirbuild.h"
#include "syntax/ast.h"

/* build_expr.c (a35) calls the closure builder (d10), which is not part of
 * this stage; these stubs keep the unit-test link self-contained. */
void bld_closure(Bld *b, const struct HirExpr *e, SirPlace *dst) {
    (void)b;
    (void)e;
    (void)dst;
}

void bld_capture_analyze(Bld *b, const struct HirExpr *closure,
                         HirCapture **out, uint32_t *n) {
    (void)b;
    (void)closure;
    if (out)
        *out = NULL;
    if (n)
        *n = 0;
}

typedef struct GotoFix {
    Hb f;
    SrcMap *sm;
    Diags *diags;
    SirBody *body;
    Bld bld;
    SirTy t_own;
    uint32_t next_node;
} GotoFix;

static Node *mk_node(GotoFix *g, NodeKind k, Sym name) {
    Node *n = arena_alloc(g->f.a, sizeof *n);

    n->kind = (uint16_t)k;
    n->id = ++g->next_node;
    n->name = name;
    return n;
}

static HirBlock *mk_block(GotoFix *g, HirStmt **v, uint32_t n) {
    HirBlock *b = arena_alloc(g->f.a, sizeof *b);

    b->pos = g->f.at;
    if (n) {
        b->stmts.v = arena_alloc(g->f.a, (size_t)n * sizeof *b->stmts.v);
        memcpy(b->stmts.v, v, (size_t)n * sizeof *b->stmts.v);
        b->stmts.n = n;
    }
    return b;
}

static HirExpr *mk_bool(GotoFix *g, bool v) {
    HirExpr *e = arena_alloc(g->f.a, sizeof *e);

    e->kind = (uint32_t)HX_BOOL;
    e->pos = g->f.at;
    e->ast = mk_node(g, NK_BOOL, 0);
    e->ty = g->f.t_bool;
    e->lit.u.b = v;
    return e;
}

static HirStmt *mk_expr_stmt(GotoFix *g) {
    HirStmt *s = arena_alloc(g->f.a, sizeof *s);

    s->kind = (uint32_t)HS_EXPR;
    s->pos = g->f.at;
    s->ast = mk_node(g, NK_EXPR_STMT, 0);
    s->e = mk_bool(g, true);
    return s;
}

/* `var NAME = true` where NAME has the needs-drop owner type. */
static HirStmt *mk_let_own(GotoFix *g, const char *name) {
    HirStmt *s = arena_alloc(g->f.a, sizeof *s);
    HirPat *pat = arena_alloc(g->f.a, sizeof *pat);
    HirDef *def = arena_alloc(g->f.a, sizeof *def);
    Node *n = mk_node(g, NK_LET, 0);

    def->kind = DK_LOCAL;
    def->flags = DF_MUTABLE;
    def->name = HB_sym(&g->f, name);
    def->pos = g->f.at;
    def->ast = n;
    def->ty = g->t_own;
    pat->kind = (uint32_t)HP_BIND;
    pat->pos = g->f.at;
    pat->def = def;
    pat->ast = n;
    s->kind = (uint32_t)HS_LET;
    s->pos = g->f.at;
    s->ast = n;
    s->pat = pat;
    s->init = mk_bool(g, true);
    return s;
}

static HirStmt *mk_block_stmt(GotoFix *g, HirBlock *body) {
    HirStmt *s = arena_alloc(g->f.a, sizeof *s);

    s->kind = (uint32_t)HS_BLOCK;
    s->pos = g->f.at;
    s->ast = mk_node(g, NK_BLOCK, 0);
    s->then = body;
    return s;
}

static HirStmt *mk_defer(GotoFix *g, HirBlock *body) {
    HirStmt *s = arena_alloc(g->f.a, sizeof *s);

    s->kind = (uint32_t)HS_DEFER;
    s->pos = g->f.at;
    s->ast = mk_node(g, NK_DEFER, 0);
    s->then = body;
    return s;
}

static HirStmt *mk_goto(GotoFix *g, const char *name) {
    HirStmt *s = arena_alloc(g->f.a, sizeof *s);

    s->kind = (uint32_t)HS_GOTO;
    s->pos = g->f.at;
    s->ast = mk_node(g, NK_GOTO, HB_sym(&g->f, name));
    return s;
}

static HirStmt *mk_label(GotoFix *g, const char *name, HirStmt *inner, HirDef **def_out) {
    HirStmt *s = arena_alloc(g->f.a, sizeof *s);
    HirDef *def = arena_alloc(g->f.a, sizeof *def);
    Node *n = mk_node(g, NK_LABEL, HB_sym(&g->f, name));
    HirStmt *one[1];

    def->kind = DK_LABEL;
    def->name = n->name;
    def->pos = g->f.at;
    def->ast = NULL;            /* stamped by the label lowering, as in M2 */
    one[0] = inner;
    s->kind = (uint32_t)HS_LABEL;
    s->pos = g->f.at;
    s->ast = n;
    s->def = def;
    s->then = mk_block(g, one, 1);
    if (def_out)
        *def_out = def;
    return s;
}

static HirStmt *mk_while(GotoFix *g, bool cond, HirBlock *body) {
    HirStmt *s = arena_alloc(g->f.a, sizeof *s);

    s->kind = (uint32_t)HS_WHILE;
    s->pos = g->f.at;
    s->ast = mk_node(g, NK_WHILE, 0);
    s->e = mk_bool(g, cond);
    s->then = body;
    return s;
}

static HirStmt *mk_break(GotoFix *g, HirDef *label) {
    HirStmt *s = arena_alloc(g->f.a, sizeof *s);

    s->kind = (uint32_t)HS_BREAK;
    s->pos = g->f.at;
    s->ast = mk_node(g, NK_BREAK, label ? label->name : 0);
    s->def = label;
    return s;
}

static void gf_init(GotoFix *g) {
    memset(g, 0, sizeof *g);
    HB_init(&g->f);
    g->sm = srcmap_new();
    g->diags = diags_new(g->sm);
    g->t_own = HB_ty_named(&g->f, STK_OWN, "own");
    HB_tyof(g->t_own)->needs_drop = true;
    g->body = HB_body(&g->f, "f");
    g->body->entry = HB_block(g->body);
    g->bld.a = g->f.a;
    g->bld.body = g->body;
    g->bld.tv = g->f.tv;
    g->bld.diags = g->diags;
    g->bld.cur = SIR_NONE;
    g->bld.next_defer_copy = SIR_NONE;
    g->bld.locals = map_new_ptr();
    g->bld.labels = map_new_ptr();
    bld_set_cur(&g->bld, g->body->entry);
    bld_scope_push(&g->bld, BS_FN, SIR_NONE);
}

/* Lower the function body, finish the scopes, classify and number.  Returns
 * the error count and reports the verifier result through *verify_rc. */
static uint32_t gf_run(GotoFix *g, HirBlock *fn, int *verify_rc) {
    uint32_t errs;

    bld_block(&g->bld, fn, NULL);
    while (g->bld.scopes.n > 0)
        bld_scope_pop(&g->bld);
    if (g->bld.cur != SIR_NONE) {
        SirTerm t;

        memset(&t, 0, sizeof t);
        t.kind = (uint8_t)TM_RETURN;
        t.org = bld_origin(&g->bld, NULL);
        bld_term(&g->bld, t);
    }
    sir_classify_locals(g->body);
    sir_number(g->body);
    errs = (uint32_t)diags_count(g->diags, SEV_ERROR);
    if (verify_rc)
        *verify_rc = sir_verify(g->body, NULL);
    return errs;
}

static void gf_free(GotoFix *g) {
    map_free(g->bld.locals);
    map_free(g->bld.labels);
    vec_free(&g->bld.scopes);
    diags_free(g->diags);
    srcmap_free(g->sm);
    HB_free(&g->f);
}

/* Count statements of KIND in the body, optionally only for local LOCAL. */
static uint32_t count_stmt(const SirBody *b, uint8_t kind, SirLocal local, bool match_local) {
    uint32_t i, j, n = 0;

    for (i = 0; i < b->nblocks; i++) {
        const SirBlockData *bd = &b->blocks[i];

        for (j = 0; j < bd->nstmt; j++) {
            const SirStmt *s = &bd->stmt[j];

            if (s->kind != kind)
                continue;
            if (match_local) {
                SirLocal l = (kind == ST_STORAGE_DEAD) ? s->u.local
                                                       : s->u.drop.place.id;

                if (l != local)
                    continue;
            }
            n++;
        }
    }
    return n;
}

static void test_forward_same_block(void) {
    GotoFix g;
    HirStmt *st[2];
    int vrc = 0;
    uint32_t errs;

    gf_init(&g);
    st[0] = mk_goto(&g, "L");
    st[1] = mk_label(&g, "L", mk_expr_stmt(&g), NULL);
    errs = gf_run(&g, mk_block(&g, st, 2), &vrc);
    CHECK_EQ_INT(errs, 0);
    CHECK_EQ_INT(vrc, 0);
    CHECK(g.body->nblocks >= 2);
    gf_free(&g);
}

static void test_backward_same_block(void) {
    GotoFix g;
    HirStmt *st[2];
    int vrc = 0;
    uint32_t errs;

    gf_init(&g);
    st[0] = mk_label(&g, "L", mk_expr_stmt(&g), NULL);
    st[1] = mk_goto(&g, "L");
    errs = gf_run(&g, mk_block(&g, st, 2), &vrc);
    CHECK_EQ_INT(errs, 0);
    CHECK_EQ_INT(vrc, 0);
    gf_free(&g);
}

/* SI-065: forward goto over a defer statement of the label's block is E403. */
static void test_forward_over_defer_e403(void) {
    GotoFix g;
    HirStmt *st[3];
    int vrc = 0;
    uint32_t errs;

    gf_init(&g);
    st[0] = mk_goto(&g, "L");
    st[1] = mk_defer(&g, mk_block(&g, NULL, 0));
    st[2] = mk_label(&g, "L", mk_expr_stmt(&g), NULL);
    errs = gf_run(&g, mk_block(&g, st, 3), &vrc);
    CHECK_EQ_INT(errs, 1);
    CHECK_EQ_INT(vrc, 0);
    gf_free(&g);
}

static void test_forward_over_owner_e403(void) {
    GotoFix g;
    HirStmt *st[3];
    int vrc = 0;
    uint32_t errs;

    gf_init(&g);
    st[0] = mk_goto(&g, "L");
    st[1] = mk_let_own(&g, "x");
    st[2] = mk_label(&g, "L", mk_expr_stmt(&g), NULL);
    errs = gf_run(&g, mk_block(&g, st, 3), &vrc);
    CHECK_EQ_INT(errs, 1);
    CHECK_EQ_INT(vrc, 0);
    gf_free(&g);
}

static void test_backward_over_owner_e403(void) {
    GotoFix g;
    HirStmt *st[3];
    int vrc = 0;
    uint32_t errs;

    gf_init(&g);
    st[0] = mk_label(&g, "L", mk_expr_stmt(&g), NULL);
    st[1] = mk_let_own(&g, "x");
    st[2] = mk_goto(&g, "L");
    errs = gf_run(&g, mk_block(&g, st, 3), &vrc);
    CHECK_EQ_INT(errs, 1);
    CHECK_EQ_INT(vrc, 0);
    gf_free(&g);
}

static void test_backward_over_defer_e403(void) {
    GotoFix g;
    HirStmt *st[3];
    int vrc = 0;
    uint32_t errs;

    gf_init(&g);
    st[0] = mk_label(&g, "L", mk_expr_stmt(&g), NULL);
    st[1] = mk_defer(&g, mk_block(&g, NULL, 0));
    st[2] = mk_goto(&g, "L");
    errs = gf_run(&g, mk_block(&g, st, 3), &vrc);
    CHECK_EQ_INT(errs, 1);
    CHECK_EQ_INT(vrc, 0);
    gf_free(&g);
}

/* A jump from a sibling block to a label in another sibling block is not an
 * enclosing-block jump: E403. */
static void test_sibling_block_e403(void) {
    GotoFix g;
    HirStmt *st[2], *inner[1];
    int vrc = 0;
    uint32_t errs;

    gf_init(&g);
    inner[0] = mk_label(&g, "L", mk_expr_stmt(&g), NULL);
    st[0] = mk_block_stmt(&g, mk_block(&g, inner, 1));
    inner[0] = mk_goto(&g, "L");
    st[1] = mk_block_stmt(&g, mk_block(&g, inner, 1));
    errs = gf_run(&g, mk_block(&g, st, 2), &vrc);
    CHECK_EQ_INT(errs, 1);
    CHECK_EQ_INT(vrc, 0);
    gf_free(&g);
}

/* A forward jump out of an inner block to a label in the enclosing block:
 * allowed, and the inner block's owner drop, defer copy and storage-dead run
 * on the exit edge (in the trampoline block). */
static void test_forward_leaves_block_runs_exit(void) {
    GotoFix g;
    HirStmt *outer[2], *inner[3], *defer_body[1];
    int vrc = 0;
    uint32_t errs, drops, dead;
    SirLocal x;

    gf_init(&g);
    inner[0] = mk_let_own(&g, "x");
    defer_body[0] = mk_expr_stmt(&g);
    inner[1] = mk_defer(&g, mk_block(&g, defer_body, 1));
    inner[2] = mk_goto(&g, "L");
    outer[0] = mk_block_stmt(&g, mk_block(&g, inner, 3));
    outer[1] = mk_label(&g, "L", mk_expr_stmt(&g), NULL);
    errs = gf_run(&g, mk_block(&g, outer, 2), &vrc);
    CHECK_EQ_INT(errs, 0);
    CHECK_EQ_INT(vrc, 0);
    /* The owner local is dropped and its storage ended on the exit edge. */
    CHECK(g.body->nlocals >= 1);
    x = 0;
    drops = count_stmt(g.body, ST_DROP, x, true);
    dead = count_stmt(g.body, ST_STORAGE_DEAD, x, true);
    CHECK(drops >= 1);
    CHECK(dead >= 1);
    /* A fresh defer copy was lowered for the edge. */
    CHECK(g.bld.next_defer_copy != SIR_NONE);
    CHECK_EQ_INT(g.bld.next_defer_copy, 1);
    gf_free(&g);
}

/* A backward jump out of an inner block to an enclosing label runs the inner
 * scope's exit sequence through bld_exit at the goto. */
static void test_backward_leaves_block_runs_exit(void) {
    GotoFix g;
    HirStmt *outer[2], *inner[2];
    int vrc = 0;
    uint32_t errs, drops, dead;

    gf_init(&g);
    outer[0] = mk_label(&g, "L", mk_expr_stmt(&g), NULL);
    inner[0] = mk_let_own(&g, "x");
    inner[1] = mk_goto(&g, "L");
    outer[1] = mk_block_stmt(&g, mk_block(&g, inner, 2));
    errs = gf_run(&g, mk_block(&g, outer, 2), &vrc);
    CHECK_EQ_INT(errs, 0);
    CHECK_EQ_INT(vrc, 0);
    drops = count_stmt(g.body, ST_DROP, 0, true);
    dead = count_stmt(g.body, ST_STORAGE_DEAD, 0, true);
    CHECK(drops >= 1);
    CHECK(dead >= 1);
    gf_free(&g);
}

/* A labelled loop still goes through build_loop.c: the label is installed on
 * the BS_LOOP scope, the header is marked, and `break L` targets the exit. */
static void test_labelled_loop(void) {
    GotoFix g;
    HirStmt *st[1], *body[1];
    HirDef *lab = NULL;
    int vrc = 0;
    uint32_t errs, i;
    bool header = false;

    gf_init(&g);
    body[0] = mk_break(&g, NULL);
    {
        HirStmt *w = mk_while(&g, true, mk_block(&g, body, 1));

        /* The labelled loop's label definition is shared with `break L`. */
        st[0] = mk_label(&g, "L", w, &lab);
        body[0] = mk_break(&g, lab);
    }
    errs = gf_run(&g, mk_block(&g, st, 1), &vrc);
    CHECK_EQ_INT(errs, 0);
    CHECK_EQ_INT(vrc, 0);
    for (i = 0; i < g.body->nblocks; i++)
        if (g.body->blocks[i].flags & BF_LOOP_HEADER)
            header = true;
    CHECK(header);
    gf_free(&g);
}

/* A forward `goto` to a label that is never defined keeps a structurally
 * valid SIR (the trampoline holds an unreachable trap).  M3 does not resolve
 * goto targets yet, so no diagnostic is produced here (documented gap). */
static void test_undefined_label_verifies(void) {
    GotoFix g;
    HirStmt *st[1];
    int vrc = 0;
    uint32_t errs;

    gf_init(&g);
    st[0] = mk_goto(&g, "missing");
    errs = gf_run(&g, mk_block(&g, st, 1), &vrc);
    CHECK_EQ_INT(errs, 0);
    CHECK_EQ_INT(vrc, 0);
    gf_free(&g);
}

int main(void) {
    test_forward_same_block();
    test_backward_same_block();
    test_forward_over_defer_e403();
    test_forward_over_owner_e403();
    test_backward_over_owner_e403();
    test_backward_over_defer_e403();
    test_sibling_block_e403();
    test_forward_leaves_block_runs_exit();
    test_backward_leaves_block_runs_exit();
    test_labelled_loop();
    test_undefined_label_verifies();
    TEST_MAIN_END();
}
