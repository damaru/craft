#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "lexfix.h"
#include "syntax/ast_priv.h"

#include <stdlib.h>

static int visits;

static int count(const Node *n, int depth, void *ud) {
    (void)n; (void)depth; (void)ud;
    visits++;
    return 0;
}

int main(void) {
    Fix f;
    Span sp = { 0, 0, 0 };
    Node *root, *child, *clone;
    OriginId org, org2;
    Pos p;
    const Origin *o;
    char *buf = NULL;
    size_t len = 0;
    FILE *mem;

    fix_open(&f, "x");
    sp.file = f.file;
    sp.lo = 1;
    sp.hi = 4;
    root = ast_alloc(f.ast, NK_FN, sp);
    child = ast_alloc(f.ast, NK_IDENT, sp);
    child->name = intern(f.in, "x", 1);
    root->a = child;

    visits = 0;
    ast_visit(root, count, NULL, NULL);
    CHECK_EQ_INT(visits, 2);

    org = ast_origin_new(f.ast, (Span){ f.file, 0, 1 }, (Span){ f.file, 10, 20 }, 0, 0);
    CHECK_EQ_INT(org, 1);
    o = ast_origin(f.ast, org);
    CHECK(o != NULL);
    CHECK_EQ_INT(o->call.lo, 10);
    CHECK(ast_origin(f.ast, 0) == NULL);
    CHECK(ast_origin(f.ast, 99) == NULL);

    clone = (Node *)ast_splice_clone(f.ast, root, org);
    CHECK(clone != root);
    CHECK(clone->id != root->id);
    CHECK_EQ_INT(clone->org, org);
    CHECK(clone->a != NULL);
    CHECK(clone->a->id != child->id);
    CHECK_EQ_INT(clone->a->org, org);
    CHECK_EQ_STR(node_text(f.ast, clone->a->name), "x");

    p = node_call_pos(f.ast, clone);
    CHECK_EQ_INT(p.off, 10);
    p = node_call_pos(f.ast, root);
    CHECK_EQ_INT(p.off, 1);

    org2 = ast_origin_new(f.ast, (Span){ f.file, 0, 1 }, (Span){ f.file, 30, 40 }, org, 0);
    CHECK_EQ_INT(org2, 2);
    {
        /* A node of the inner expansion (org2's parent is org) still points at
           the outermost call site, the user's own code (SY-M10). */
        Node *inner = (Node *)ast_splice_clone(f.ast, root, org2);

        p = node_call_pos(f.ast, inner);
        CHECK_EQ_INT(p.off, 10);
    }

    ast_diag(f.ast, SEV_ERROR, 100, clone, "boom");
    CHECK_EQ_INT(diags_count(f.diags, SEV_ERROR), 1);
    mem = open_memstream(&buf, &len);
    diags_print(f.diags, mem, true);
    fclose(mem);
    CHECK(strstr(buf, "\"notes\":[{\"message\":\"expanded from here\"") != NULL);
    CHECK(strstr(buf, "\"line\":1") != NULL);
    free(buf);

    fix_close(&f);
    TEST_MAIN_END()
}
