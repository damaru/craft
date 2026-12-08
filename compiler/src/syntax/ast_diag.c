#include "ast.h"

#include <stdarg.h>
#include <stdlib.h>

#include "codes.h"

DiagId ast_diag(const Ast *ast, Severity sev, unsigned code, const Node *at, const char *fmt, ...) {
    va_list ap, cp;
    int n;
    char *buf;
    DiagId id;

    va_start(ap, fmt);
    va_copy(cp, ap);
    n = vsnprintf(NULL, 0, fmt, cp);
    va_end(cp);
    if (n < 0)
        n = 0;
    buf = xmalloc((size_t)n + 1);
    buf[0] = 0;
    vsnprintf(buf, (size_t)n + 1, fmt, ap);
    va_end(ap);

    id = diag_add(ast_diags(ast), sev, code, node_pos(at), "%s", buf);
    if (at->org != 0)
        diag_note(ast_diags(ast), id, node_call_pos(ast, at), "expanded from here");
    free(buf);
    return id;
}
