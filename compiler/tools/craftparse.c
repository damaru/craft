#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base.h"
#include "syntax/ast.h"
#include "syntax/lexer.h"
#include "syntax/parser.h"

static char *slurp(FILE *f, size_t *len) {
    char *buf = NULL;
    size_t cap = 0, n = 0;

    for (;;) {
        if (n == cap) {
            cap = cap ? cap * 2 : 4096;
            buf = xrealloc(buf, cap);
        }
        size_t got = fread(buf + n, 1, cap - n, f);
        n += got;
        if (got == 0)
            break;
    }
    *len = n;
    return buf;
}

static void usage(void) {
    fputs("usage: craftparse [--tokens] [--dump-ast] [--ids] [--spans] [--eager]\n"
          "               [--compiler-unit] [--cat] FILE...\n", stderr);
}

int main(int argc, char **argv) {
    int tokens = 0, dump = 0, ids = 0, spans = 0, eager = 0, cunit = 0, cat = 0;
    Arena *arena;
    Interner *in;
    SrcMap *map;
    Diags *diags;
    Ast *ast;
    int rc;

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];

        if (strcmp(a, "--tokens") == 0) tokens = 1;
        else if (strcmp(a, "--dump-ast") == 0) dump = 1;
        else if (strcmp(a, "--ids") == 0) ids = 1;
        else if (strcmp(a, "--spans") == 0) spans = 1;
        else if (strcmp(a, "--eager") == 0) eager = 1;
        else if (strcmp(a, "--compiler-unit") == 0) cunit = 1;
        else if (strcmp(a, "--cat") == 0) cat = 1;
        else if (strcmp(a, "--parse-only") == 0) dump = 0, tokens = 0;
        else if (a[0] == '-' && a[1] != 0) {
            usage();
            return 2;
        }
    }

    if (argc == 1) {
        usage();
        return 2;
    }

    arena = arena_new();
    in = intern_new();
    map = srcmap_new();
    diags = diags_new(map);
    ast = ast_new(arena, in, map, diags);

    for (int i = 1; i < argc; i++) {
        const char *path = argv[i];
        FILE *f;
        char *text;
        size_t len = 0;
        FileId id;
        unsigned nerr = 0;
        TokVec tv;
        ParseOpts po;
        const Node *tree;

        if (path[0] == '-' && path[1] != 0)
            continue;
        if (strcmp(path, "-") == 0)
            f = stdin;
        else
            f = fopen(path, "rb");
        if (!f) {
            fprintf(stderr, "craftparse: cannot read %s\n", path);
            rc = 2;
            goto done;
        }
        text = slurp(f, &len);
        if (f != stdin)
            fclose(f);
        if (len >= 3 && memcmp(text, "\xEF\xBB\xBF", 3) == 0) {
            memmove(text, text + 3, len - 3);
            len -= 3;
        }
        if (cat)
            fwrite(text, 1, len, stdout);
        id = srcmap_add(map, path, text, len);
        tv = lex_file(ast, id, &nerr);
        if (tokens)
            tok_dump(stdout, ast, tv.v, tv.n);

        po.compiler_unit = cunit != 0;
        po.eager_branches = eager != 0;
        po.dynamic = false;
        po.splices = false;
        po.max_errors = 0;
        tree = parse_file(ast, id, &po);
        if (dump && tree) {
            unsigned opts = 0;

            if (ids)
                opts |= DUMP_IDS;
            if (spans)
                opts |= DUMP_SPANS;
            ast_dump(stdout, ast, tree, opts);
        }
        free(text);
    }

    diags_print(diags, stderr, false);
    rc = diags_count(diags, SEV_ERROR) ? 1 : 0;

done:
    ast_free(ast);
    diags_free(diags);
    srcmap_free(map);
    intern_free(in);
    arena_free(arena);
    return rc;
}
