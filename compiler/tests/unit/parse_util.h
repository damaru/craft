#ifndef SC_TEST_PARSE_UTIL_H
#define SC_TEST_PARSE_UTIL_H

/* Include this after defining _POSIX_C_SOURCE 200809L (open_memstream). */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "harness.h"
#include "syntax/ast.h"
#include "syntax/lexer.h"
#include "syntax/parser.h"

/* Parses SRC in category CAT and returns the dump (caller frees). */
static inline char *parse_dump(const char *src, ParseCat cat, unsigned opts) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    SrcMap *m = srcmap_new();
    Diags *d = diags_new(m);
    Ast *ast = ast_new(a, in, m, d);
    FileId f = srcmap_add(m, "t.craft", src, strlen(src));
    ParseOpts po;
    const Node *n;
    char *buf = NULL;
    size_t len = 0;
    FILE *mem;

    memset(&po, 0, sizeof po);
    po.splices = true;
    if (cat == PC_FILE) {
        n = parse_file(ast, f, &po);
    } else {
        unsigned nerr = 0;
        TokVec tv = lex_file(ast, f, &nerr);

        n = parse_tokens(ast, tv.v, tv.n, cat, 0, &po);
    }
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

/* Parses SRC and reports the first error code and position; returns nonzero
 * when a diagnostic was reported. */
static inline int parse_err(const char *src, ParseCat cat, int *code, int *line, int *col) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    SrcMap *m = srcmap_new();
    Diags *d = diags_new(m);
    Ast *ast = ast_new(a, in, m, d);
    FileId f = srcmap_add(m, "t.craft", src, strlen(src));
    ParseOpts po;

    *code = *line = *col = 0;
    memset(&po, 0, sizeof po);
    po.splices = true;
    if (cat == PC_FILE) {
        parse_file(ast, f, &po);
    } else {
        unsigned nerr = 0;
        TokVec tv = lex_file(ast, f, &nerr);

        parse_tokens(ast, tv.v, tv.n, cat, 0, &po);
    }
    {
        char *buf = NULL;
        size_t len = 0;
        FILE *mem = open_memstream(&buf, &len);
        const char *p;

        diags_print(d, mem, true);
        fclose(mem);
        p = strstr(buf, "\"code\":\"E");
        if (p) {
            const char *l;
            const char *c;

            p += 9;
            while (*p && !isdigit((unsigned char)*p))
                p++;
            *code = atoi(p);
            l = strstr(buf, "\"line\":");
            c = strstr(buf, "\"col\":");
            *line = l ? atoi(l + 7) : 0;
            *col = c ? atoi(c + 6) : 0;
        }
        free(buf);
    }
    ast_free(ast);
    diags_free(d);
    srcmap_free(m);
    intern_free(in);
    arena_free(a);
    return *code != 0;
}

/* Number of error diagnostics a parse of SRC reports. */
static inline int parse_nerr(const char *src, ParseCat cat) {
    Arena *a = arena_new();
    Interner *in = intern_new();
    SrcMap *m = srcmap_new();
    Diags *d = diags_new(m);
    Ast *ast = ast_new(a, in, m, d);
    FileId f = srcmap_add(m, "t.craft", src, strlen(src));
    ParseOpts po;
    int n;

    memset(&po, 0, sizeof po);
    po.splices = true;
    if (cat == PC_FILE) {
        parse_file(ast, f, &po);
    } else {
        unsigned nerr = 0;
        TokVec tv = lex_file(ast, f, &nerr);

        parse_tokens(ast, tv.v, tv.n, cat, 0, &po);
    }
    n = (int)diags_count(d, SEV_ERROR);
    ast_free(ast);
    diags_free(d);
    srcmap_free(m);
    intern_free(in);
    arena_free(a);
    return n;
}

#define CHECK_DUMP(src, cat, expected) do { \
    char *sc_dump_ = parse_dump((src), (cat), 0); \
    CHECK_EQ_STR(sc_dump_, (expected)); \
    free(sc_dump_); \
} while (0)

#endif
