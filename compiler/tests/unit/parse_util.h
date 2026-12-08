#ifndef SC_TEST_PARSE_UTIL_H
#define SC_TEST_PARSE_UTIL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "syntax/ast.h"
#include "syntax/lexer.h"
#include "syntax/parser.h"

/* Include this after defining _POSIX_C_SOURCE 200809L (open_memstream).
 * Parses SRC in category CAT and returns the dump (caller frees). */
static char *parse_dump(const char *src, ParseCat cat, unsigned opts) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    SrcMap *m = srcmap_new();
    Diags *d = diags_new(m);
    Ast *ast = ast_new(a, in, m, d);
    FileId f = srcmap_add(m, "t.sc", src, strlen(src));
    unsigned nerr = 0;
    TokVec tv;
    ParseOpts po;
    const Node *n;
    char *buf = NULL;
    size_t len = 0;
    FILE *mem;

    (void)nerr;
    tv = lex_file(ast, f, &nerr);
    memset(&po, 0, sizeof po);
    po.splices = true;
    if (cat == PC_FILE)
        n = parse_file(ast, f, &po);
    else
        n = parse_tokens(ast, tv.v, tv.n - 1, cat, 0, &po);
    mem = open_memstream(&buf, &len);
    ast_dump(mem, ast, n, opts);
    fclose(mem);
    ast_free(ast);
    diags_free(d);
    srcmap_free(m);
    intern_free(in);
    arena_free(a);
    return buf;
}

/* Parses SRC and reports the first error code and position. */
static int parse_err(const char *src, ParseCat cat, int *code, int *line, int *col) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    SrcMap *m = srcmap_new();
    Diags *d = diags_new(m);
    Ast *ast = ast_new(a, in, m, d);
    FileId f = srcmap_add(m, "t.sc", src, strlen(src));
    unsigned nerr = 0;
    TokVec tv;
    ParseOpts po;

    (void)nerr;
    tv = lex_file(ast, f, &nerr);
    memset(&po, 0, sizeof po);
    po.splices = true;
    if (cat == PC_FILE)
        parse_file(ast, f, &po);
    else
        parse_tokens(ast, tv.v, tv.n - 1, cat, 0, &po);
    {
        int found = 0;
        char *buf = NULL;
        size_t len = 0;
        FILE *mem = open_memstream(&buf, &len);

        diags_print(d, mem, true);
        fclose(mem);
        {
            const char *p = strstr(buf, "\"code\":\"E");
            if (p) {
                *code = atoi(p + 9);
                {
                    const char *l = strstr(p, "\"line\":");
                    const char *c = strstr(p, "\"col\":");
                    *line = l ? atoi(l + 7) : 0;
                    *col = c ? atoi(c + 6) : 0;
                }
                found = 1;
            }
        }
        free(buf);
        ast_free(ast);
        diags_free(d);
        srcmap_free(m);
        intern_free(in);
        arena_free(a);
        (void)found;
    }
    return *code != 0;
}

#define CHECK_DUMP(src, cat, expected) do { \
    char *sc_dump_ = parse_dump((src), (cat), 0); \
    CHECK_EQ_STR(sc_dump_, (expected)); \
    free(sc_dump_); \
} while (0)

#endif
