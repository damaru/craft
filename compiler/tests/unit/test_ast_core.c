#include "harness.h"
#include "lexfix.h"
#include "syntax/ast_priv.h"

int main(void) {
    Fix f;
    Span span = { 0, 0, 0 };
    Node *a, *b;

    fix_open(&f, "x");
    span.file = f.file;
    a = ast_alloc(f.ast, NK_INT, span);
    b = ast_alloc(f.ast, NK_IDENT, span);
    CHECK_EQ_INT(a->id, 1);
    CHECK_EQ_INT(b->id, 2);
    CHECK(ast_node(f.ast, 1) == a);
    CHECK(ast_node(f.ast, 2) == b);
    CHECK(ast_node(f.ast, 0) == NULL);
    CHECK(ast_node(f.ast, 3) == NULL);
    CHECK_EQ_INT(ast_max_id(f.ast), 2);
    CHECK_EQ_INT(a->kind, NK_INT);
    CHECK_EQ_INT(node_pos(a).file, f.file);

    for (int k = 1; k < NK_COUNT; k++) {
        CHECK(nk_name((NodeKind)k)[0] != 0);
        for (int s = 0; s < 7; s++)
            CHECK(nk_slot((NodeKind)k, s) != NULL);
    }
    CHECK_EQ_STR(nk_name(NK_FN), "fn");
    CHECK_EQ_STR(nk_slot(NK_FN, 0), "head");
    CHECK_EQ_STR(nk_slot(NK_FN, 5), "params");
    CHECK_EQ_STR(nk_slot(NK_INT, 0), "");
    CHECK_EQ_STR(aux_name(NK_BINARY, BIN_ADD), "add");
    CHECK_EQ_STR(aux_name(NK_UNARY, UN_DEREF), "deref");
    CHECK(aux_name(NK_BINARY, 0) == NULL);
    CHECK(aux_name(NK_INT, 1) == NULL);
    CHECK(ast_words(f.ast)->requirement != 0);
    CHECK_EQ_STR(intern_str(ast_interner(f.ast), ast_words(f.ast)->requirement, NULL), "requirement");
    fix_close(&f);

    TEST_MAIN_END()
}
