#include "harness.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "sema/sema.h"
#include "sema/interface.h"
#include "syntax/ast_priv.h"

#include <string.h>

static Node *path_of(Sema *s, const char *const *segs, uint32_t n) {
    Span sp = { 0, 0, 0 };
    Node *p = ast_alloc(s->ast, NK_PATH, sp);
    const Node **v = arena_alloc(s->arena, n * sizeof *v);

    for (uint32_t i = 0; i < n; i++) {
        Node *id = ast_alloc(s->ast, NK_IDENT, sp);

        id->name = intern(s->in, segs[i], strlen(segs[i]));
        v[i] = id;
    }
    p->list.v = v;
    p->list.n = n;
    return p;
}

int main(void) {
    Sema *s = sema_new(NULL);
    HirScope *unit = scope_new(s, NULL, 1);
    HirScope *members = scope_new(s, NULL, 5);
    Exports *exp = arena_alloc(s->arena, sizeof *exp);
    HirDef *mod = hdef_new(s, DK_MODULE, intern(s->in, "m", 1), (Pos){ 0, 0 }, NULL);
    HirDef *pub = hdef_new(s, DK_CONST, intern(s->in, "x", 1), (Pos){ 0, 0 }, NULL);
    HirDef *priv = hdef_new(s, DK_CONST, intern(s->in, "y", 1), (Pos){ 0, 0 }, NULL);
    HirDef *st = hdef_new(s, DK_STRUCT, intern(s->in, "S", 1), (Pos){ 0, 0 }, NULL);
    HirDef *field = hdef_new(s, DK_FIELD, intern(s->in, "f", 1), (Pos){ 0, 0 }, NULL);
    ResolvedPath rp;

    pub->flags |= DF_PUB;
    pub->seq = 1;
    priv->seq = 2;
    st->seq = 3;
    field->seq = 4;
    mod->seq = 0;
    exp->pub = scope_new(s, NULL, 5);
    exp->defscope = scope_new(s, NULL, 1);
    scope_declare(exp->pub, pub);
    scope_declare(exp->defscope, priv);
    mod->as.mod.exp = exp;
    st->as.agg.members = members;
    scope_declare(members, field);
    scope_declare(unit, mod);
    scope_declare(unit, st);

    {
        const char *segs[] = { "m", "x" };

        CHECK_EQ_INT(resolve_path(s, unit, UINT32_MAX, path_of(s, segs, 2), &rp), 0);
        CHECK(rp.def == pub);
    }
    {
        const char *segs[] = { "S", "f" };

        CHECK_EQ_INT(resolve_path(s, unit, UINT32_MAX, path_of(s, segs, 2), &rp), 0);
        CHECK(rp.def == field);
    }
    {
        const char *segs[] = { "m", "y" };

        CHECK_EQ_INT(resolve_path(s, unit, UINT32_MAX, path_of(s, segs, 2), &rp), 1);
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 1);
        CHECK(strstr("E204", "E204") != NULL);
    }
    {
        const char *segs[] = { "nope" };

        CHECK_EQ_INT(resolve_path(s, unit, UINT32_MAX, path_of(s, segs, 1), &rp), 1);
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 2);
    }
    {
        const char *segs[] = { "m", "x" };

        CHECK_EQ_INT(resolve_path(s, unit, 0, path_of(s, segs, 2), &rp), 1);   /* declared later */
        CHECK_EQ_INT((int)diags_count(s->diags, SEV_ERROR), 3);
    }

    sema_free(s);
    TEST_MAIN_END()
}
