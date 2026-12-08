#include "stage_parse.h"

#include <stdio.h>

#include "syntax/ast.h"
#include "syntax/lexer.h"
#include "syntax/parser.h"

int stage_parse(Session *s, FileId root) {
    Ast *ast = ast_new(s->arena, s->in, s->map, s->diags);
    ParseOpts po;
    TokVec tv;
    unsigned nerr = 0;
    const Node *tree;

    tv = lex_file(ast, root, &nerr);
    if (s->opt->dump_tokens)
        tok_dump(stdout, ast, tv.v, tv.n);

    po.compiler_unit = s->opt->compiler_unit;
    po.eager_branches = s->opt->eager;
    po.dynamic = false;
    po.splices = false;
    po.max_errors = 0;
    tree = nerr ? NULL : parse_file(ast, root, &po);
    if (tree && s->opt->dump_ast) {
        unsigned opts = 0;

        if (s->opt->ids)
            opts |= DUMP_IDS;
        if (s->opt->spans)
            opts |= DUMP_SPANS;
        ast_dump(stdout, ast, tree, opts);
    }
    ast_free(ast);
    return 0;
}
