#include "harness.h"
#include "ct/hyg.h"
#include "sema/sema.h"
#include "syntax/ast_priv.h"

#include <stdlib.h>
#include <string.h>

static void sema_bare(Sema *s) {
    memset(s, 0, sizeof *s);
    s->arena = arena_new();
    s->in = intern_new();
    s->map = srcmap_new();
    s->diags = diags_new(s->map);
    s->ast = ast_new(s->arena, s->in, s->map, s->diags);
}

int main(void) {
    Sema s;
    FileId f;
    Span sp = { 0, 0, 0 };
    Node *n;
    HygId id;
    const HygEntry *e;
    OriginId org;

    sema_bare(&s);
    f = srcmap_add(s.map, "u.craft", "abcdefgh", 8);
    sp.file = f;
    sp.lo = 4;
    sp.hi = 5;

    org = ast_origin_new(s.ast, (Span){ f, 3, 4 }, (Span){ f, 6, 7 }, 0, 0);
    CHECK_EQ_INT(id = hyg_new(&s, org, NULL, NULL, (Pos){ f, 3 }), 1);
    e = hyg_get(&s, id);
    CHECK(e != NULL);
    CHECK_EQ_INT(e->org, org);
    CHECK_EQ_INT(e->serial, 1);
    CHECK(hyg_get(&s, 0) == NULL);
    CHECK(hyg_get(&s, 99) == NULL);

    n = ast_alloc(s.ast, NK_IDENT, sp);
    n->org = org;
    CHECK_EQ_INT(hyg_of(&s, n), org);
    n->org = 0;
    CHECK_EQ_INT(hyg_of(&s, n), 0);

    {
        Node *early = ast_alloc(s.ast, NK_IDENT, sp);

        early->org = org;
        early->span.lo = 1;
        CHECK_EQ_INT(hyg_of(&s, early), 0);   /* before the quote root */
    }

    free(s.hyg);
    ast_free(s.ast);
    diags_free(s.diags);
    srcmap_free(s.map);
    intern_free(s.in);
    arena_free(s.arena);
    TEST_MAIN_END()
}
