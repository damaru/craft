#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "sema/scope.h"
#include "syntax/parser.h"
#include "syntax/ast_priv.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static HirUnit *build(Sema *s, const char *src) {
    FileId f = srcmap_add(s->map, "u.craft", src, strlen(src));
    ParseOpts po;
    Node *file;
    HirUnit *u = arena_alloc(s->arena, sizeof *u);

    memset(&po, 0, sizeof po);
    file = (Node *)parse_file(s->ast, f, &po);
    memset(u, 0, sizeof *u);
    u->file = f;
    u->ast = file;
    u->scope = scope_new(s, NULL, 1);
    if (file)
        hir_items(s, u, file->list.v, file->list.n);
    return u;
}

int main(void) {
    const char *src =
        "const N: i32 = 3;\n"
        "struct S { x: i32, y: [4]u8 }\n"
        "enum E: u8 { A = 0, B }\n"
        "type T = [N]i32;\n"
        "fn f(a: i32) -> i32 { const b: i32 = a + N; return b; }\n";

    {
        Sema *s = sema_new(NULL);
        HirUnit *u = build(s, src);
        char *buf = NULL;
        size_t len = 0;
        FILE *mem = open_memstream(&buf, &len);
        HirDef *f;

        CHECK(u->items.n == 5);
        hir_dump_unit(s, u, mem);
        fclose(mem);
        CHECK(strstr(buf, "const N") != NULL);
        CHECK(strstr(buf, "struct S") != NULL);
        CHECK(strstr(buf, "field x: i32") != NULL);
        CHECK(strstr(buf, "enum E") != NULL);
        CHECK(strstr(buf, "alias T") != NULL);
        CHECK(strstr(buf, "fn f(a: i32) -> i32") != NULL);
        free(buf);

        f = scope_lookup(u->scope, intern(s->in, "f", 1), 0, UINT32_MAX);
        CHECK(f != NULL);
        CHECK(f->as.fn.body != NULL);
        CHECK(f->as.fn.params.n == 1);
        CHECK(f->as.fn.ret != NULL);
        sema_free(s);
    }

    {
        Sema *s = sema_new(NULL);
        HirUnit *u = build(s, "fn g() -> i32 { return missing; }\n");

        CHECK(u->items.n == 1);
        CHECK(diags_count(s->diags, SEV_ERROR) == 1);   /* unresolved name */
        sema_free(s);
    }

    TEST_MAIN_END()
}
