#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "ct/ct.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "syntax/parser.h"
#include "syntax/ast_priv.h"

#include <string.h>

int main(void) {
    Sema *s = sema_new(NULL);
    const char *src = "enum E: u8 { A, B = 5, C }\n";
    FileId f = srcmap_add(s->map, "e.craft", src, strlen(src));
    ParseOpts po;
    HirUnit *u = arena_alloc(s->arena, sizeof *u);
    Node *file;
    HirDef *e;

    memset(&po, 0, sizeof po);
    file = (Node *)parse_file(s->ast, f, &po);
    memset(u, 0, sizeof *u);
    u->file = f;
    u->ast = file;
    u->scope = scope_new(s, NULL, 1);
    CHECK_EQ_INT(unit_process(s, u), 0);
    e = scope_lookup(u->scope, intern(s->in, "E", 1), 0, UINT32_MAX);
    CHECK(e != NULL);
    CHECK_EQ_INT(enum_discs(s, e), 0);
    CHECK_EQ_INT((int)e->as.en.variants.v[0]->as.variant.disc, 0);
    CHECK_EQ_INT((int)e->as.en.variants.v[1]->as.variant.disc, 5);
    CHECK_EQ_INT((int)e->as.en.variants.v[2]->as.variant.disc, 6);
    CHECK(e->as.en.variants.v[2]->as.variant.has_disc);

    sema_free(s);
    TEST_MAIN_END()
}
