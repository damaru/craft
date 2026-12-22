#define _POSIX_C_SOURCE 200809L

#include "harness.h"

#include <string.h>

#include "ct/multi_item.h"
#include "sema/sema.h"
#include "sema/scope.h"
#include "syntax/lexer.h"
#include "syntax/parser.h"

static HirUnit *bare_unit(Sema *s) {
    HirUnit *u = arena_alloc(s->arena, sizeof *u);

    memset(u, 0, sizeof *u);
    u->scope = scope_new(s, NULL, 1);
    u->scope->unit = u;
    return u;
}

static const Node *items_of(Sema *s, const char *src) {
    FileId f = srcmap_add(s->map, "t.craft", src, strlen(src));
    unsigned nerr = 0;
    TokVec tv = lex_file(s->ast, f, &nerr);
    ParseOpts po;

    memset(&po, 0, sizeof po);
    return parse_tokens(s->ast, tv.v, tv.n, PC_ITEMS, 0, &po);
}

/* The tree an expansion receives: the parsed quote template cloned with a
   fresh origin, exactly as expand_call instantiates one.  The origin is what
   stamps the items and the names they write, so they are distinguishable from
   the calling unit's names (Q152). */
static const Node *instantiated(Sema *s, const Node *tmpl, OriginId *org) {
    Span span = tmpl->span;

    span.lo = 0;
    span.hi = UINT32_MAX;
    *org = ast_origin_new(s->ast, span, tmpl->span, 0, 0);
    return ast_splice_subst(s->ast, tmpl, *org, NULL, 0);
}

static const char *sym_name(Sema *s, const HirDef *d) {
    return node_text(s->ast, d->name);
}

int main(void) {
    Sema *s = sema_new(NULL);
    HirUnit *u = bare_unit(s);
    const Node *tmpl = items_of(s, "struct A { n: i32 }\nstruct B { a: A }\n");
    const Node *decl;
    CtMulti m1, m2, empty;
    OriginId org1, org2;
    Pos at = { 0, 0 };

    CHECK(tmpl != NULL && tmpl->kind == NK_SEQ);
    CHECK_EQ_INT(tmpl->list.n, 2);
    decl = instantiated(s, tmpl, &org1);

    /* one expansion: two items, the second referring to the first */
    CHECK_EQ_INT(ct_multi_begin(s, u, u->scope, org1, NULL, at, &m1), 0);
    CHECK_EQ_INT(ct_multi_add(s, &m1, decl), 0);
    CHECK_EQ_INT(m1.items.n, 2);
    CHECK_EQ_STR(sym_name(s, m1.items.v[0]), "A");
    CHECK_EQ_STR(sym_name(s, m1.items.v[1]), "B");
    CHECK_EQ_INT(m1.items.v[0]->kind, DK_STRUCT);
    CHECK_EQ_INT(m1.items.v[1]->kind, DK_STRUCT);
    CHECK(m1.items.v[0]->hyg != 0);
    CHECK_EQ_INT(m1.items.v[0]->hyg, m1.items.v[1]->hyg);
    CHECK_EQ_INT(m1.items.v[0]->seq, 1);
    CHECK_EQ_INT(m1.items.v[1]->seq, 2);
    CHECK(m1.items.v[1]->as.agg.fields.v[0]->as.field.ty != NULL);
    CHECK(m1.items.v[1]->as.agg.fields.v[0]->as.field.ty->def == m1.items.v[0]);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);

    /* a second expansion of the same macro in the same unit: same names,
     * fresh stamp, its own A, no collision */
    decl = instantiated(s, tmpl, &org2);
    CHECK_EQ_INT(ct_multi_begin(s, u, u->scope, org2, NULL, at, &m2), 0);
    CHECK_EQ_INT(ct_multi_add(s, &m2, decl), 0);
    CHECK_EQ_INT(m2.items.n, 2);
    CHECK_EQ_STR(sym_name(s, m2.items.v[0]), "A");
    CHECK_EQ_STR(sym_name(s, m2.items.v[1]), "B");
    CHECK(m2.items.v[0]->hyg != m1.items.v[0]->hyg);
    CHECK(m2.items.v[0] != m1.items.v[0]);
    CHECK(m2.items.v[1]->as.agg.fields.v[0]->as.field.ty->def == m2.items.v[0]);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);

    /* an empty expansion yields no items and no error */
    CHECK_EQ_INT(ct_multi_begin(s, u, u->scope, org2, NULL, at, &empty), 0);
    CHECK_EQ_INT(ct_multi_add(s, &empty, NULL), 0);
    CHECK_EQ_INT(empty.items.n, 0);
    CHECK_EQ_INT(ct_multi_add(s, &empty, items_of(s, "")), 0);
    CHECK_EQ_INT(empty.items.n, 0);
    CHECK_EQ_INT(diags_count(s->diags, SEV_ERROR), 0);

    sema_free(s);
    TEST_MAIN_END()
}
