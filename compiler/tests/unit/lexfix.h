#ifndef SC_TEST_LEXFIX_H
#define SC_TEST_LEXFIX_H

#include <string.h>

#include "syntax/ast.h"
#include "syntax/lexer.h"

typedef struct {
    Arena *arena;
    Interner *in;
    SrcMap *map;
    Diags *diags;
    Ast *ast;
    FileId file;
    TokVec toks;
    unsigned nerr;
} Fix;

static void fix_open(Fix *f, const char *src) {
    memset(f, 0, sizeof *f);
    f->arena = arena_new();
    f->in = intern_new();
    f->map = srcmap_new();
    f->diags = diags_new(f->map);
    f->ast = ast_new(f->arena, f->in, f->map, f->diags);
    f->file = srcmap_add(f->map, "t.craft", src, strlen(src));
    f->toks = lex_file(f->ast, f->file, &f->nerr);
}

static void fix_close(Fix *f) {
    ast_free(f->ast);
    diags_free(f->diags);
    srcmap_free(f->map);
    intern_free(f->in);
    arena_free(f->arena);
}

#endif
