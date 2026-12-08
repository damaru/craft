#define _POSIX_C_SOURCE 200809L
#include "harness.h"
#include "lexfix.h"
#include "syntax/ast_priv.h"

#include <stdlib.h>

static Sym sym_of(Ast *ast, const char *s) {
    return intern(ast_interner(ast), s, strlen(s));
}

int main(void) {
    Fix f;
    Span sp = { 0, 0, 0 };
    Node *file, *fn, *body, *ret, *val;
    Node **items;
    NodeList list;
    char *buf = NULL;
    size_t len = 0;
    FILE *mem;

    fix_open(&f, "x");
    sp.file = f.file;
    file = ast_alloc(f.ast, NK_FILE, sp);
    fn = ast_alloc(f.ast, NK_FN, sp);
    body = ast_alloc(f.ast, NK_BLOCK, sp);
    ret = ast_alloc(f.ast, NK_RETURN, sp);
    val = ast_alloc(f.ast, NK_INT, sp);

    fn->name = sym_of(f.ast, "main");
    fn->c = body;
    {
        const Node **stmts = arena_alloc(f.arena, sizeof(Node *));
        stmts[0] = ret;
        body->list.v = stmts;
        body->list.n = 1;
    }
    ret->a = val;
    val->name = sym_of(f.ast, "0");
    val->val = 0;

    items = arena_alloc(f.arena, sizeof(Node *));
    items[0] = fn;
    list.v = (const Node **)items;
    list.n = 1;
    file->list = list;

    mem = open_memstream(&buf, &len);
    ast_dump(mem, f.ast, file, 0);
    fclose(mem);
    CHECK_EQ_STR(buf,
                 "file\n"
                 "  items:\n"
                 "    - fn \"main\"\n"
                 "      body: block\n"
                 "        stmts:\n"
                 "          - return\n"
                 "            value: int \"0\" =0\n");
    free(buf);

    CHECK_EQ_STR(nk_name(NK_FILE), "file");
    fix_close(&f);

    TEST_MAIN_END()
}
