#include "parser.h"

#include "codes.h"

/* Stub until M1b: the parser reports E114 and yields no tree.  Keeping the
 * entry points here lets the driver, the tool and the tests link. */

static const Node *not_implemented(Ast *ast, FileId f) {
    Node at = { 0 };

    at.span.file = f;
    ast_diag(ast, SEV_ERROR, E_114, &at, "parser not implemented");
    return NULL;
}

const Node *parse_file(Ast *ast, FileId f, const ParseOpts *o) {
    (void)o;
    return not_implemented(ast, f);
}

const Node *parse_buffer(Ast *ast, const char *path, const char *text, size_t len, const ParseOpts *o) {
    FileId f = srcmap_add(ast_srcmap(ast), path, text, len);

    return parse_file(ast, f, o);
}

const Node *parse_tokens(Ast *ast, const Token *v, uint32_t n, ParseCat cat, OriginId org,
                         const ParseOpts *o) {
    (void)v;
    (void)n;
    (void)cat;
    (void)org;
    (void)o;
    return not_implemented(ast, 0);
}
