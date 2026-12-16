#include "ast.h"

#include <stdlib.h>
#include <string.h>

#include "lit.h"

static const char *const flag_names[] = {
    "pub", "unsafe", "ct", "diverges", "variadic", "foreign", "export", "intrinsic",
    "req-op", "var", "rest", "incl", "paren", "neg", "zero-fill", "err-defer",
    "default", "expr-arm", "has-captures", "file-pragma", "sugar", "bare",
    "overflow", "raw", "tail", "dynamic", "rest-splice", "out"
};

static void indent(FILE *out, int depth) {
    for (int i = 0; i < depth; i++)
        fputs("  ", out);
}

static void dump_node(FILE *out, const Ast *ast, const Node *n, const char *slot,
                      int depth, unsigned opts);

static void dump_list(FILE *out, const Ast *ast, NodeList l, const char *label,
                      int depth, unsigned opts) {
    if (!l.v || l.n == 0)
        return;
    indent(out, depth);
    fprintf(out, "%s:\n", label);
    for (uint32_t i = 0; i < l.n; i++)
        if (l.v[i])
            dump_node(out, ast, l.v[i], "-", depth + 1, opts);
}

static void dump_node(FILE *out, const Ast *ast, const Node *n, const char *slot,
                      int depth, unsigned opts) {
    indent(out, depth);
    if (slot) {
        if (strcmp(slot, "-") == 0)
            fputs("- ", out);
        else
            fprintf(out, "%s: ", slot);
    }
    if (opts & DUMP_IDS)
        fprintf(out, "#%u ", (unsigned)n->id);
    fputs(nk_name((NodeKind)n->kind), out);

    if (n->name != 0) {
        fputc(' ', out);
        fputc('"', out);
        if (n->kind == NK_STRING) {
            size_t len = 0;
            const char *bytes = intern_str(ast_interner(ast), n->name, &len);
            lit_escape(out, bytes, len);
        } else {
            const char *text = node_text(ast, n->name);
            lit_escape(out, text, strlen(text));
        }
        fputc('"', out);
    }

    switch (n->kind) {
    case NK_INT:
    case NK_CHAR:
    case NK_DURATION:
    case NK_BOOL:
    case NK_TUPLE_FIELD:
        fprintf(out, " =%llu", (unsigned long long)n->val);
        break;
    default:
        break;
    }

    {
        const char *aux = aux_name((NodeKind)n->kind, n->aux);
        if (aux)
            fprintf(out, " %s", aux);
    }

    for (size_t i = 0; i < sizeof flag_names / sizeof flag_names[0]; i++)
        if (n->flags & (1u << i))
            fprintf(out, " +%s", flag_names[i]);
    if (opts & DUMP_SPANS) {
        LineCol lo = srcmap_linecol(ast_srcmap(ast), (Pos){ n->span.file, n->span.lo });
        LineCol hi = srcmap_linecol(ast_srcmap(ast), (Pos){ n->span.file, n->span.hi });
        fprintf(out, " @%u:%u-%u:%u", (unsigned)lo.line, (unsigned)lo.col,
                (unsigned)hi.line, (unsigned)hi.col);
    }
    fputc('\n', out);

    dump_list(out, ast, n->pragmas, "pragma", depth + 1, opts);
    {
        const Node *kids[5] = { n->a, n->b, n->c, n->d, n->e };
        for (int i = 0; i < 5; i++) {
            const char *label = nk_slot((NodeKind)n->kind, i);
            if (kids[i] && label[0])
                dump_node(out, ast, kids[i], label, depth + 1, opts);
        }
    }
    dump_list(out, ast, n->list, nk_slot((NodeKind)n->kind, 5), depth + 1, opts);
    dump_list(out, ast, n->list2, nk_slot((NodeKind)n->kind, 6), depth + 1, opts);
}

void ast_dump(FILE *out, const Ast *ast, const Node *root, unsigned opts) {
    if (root)
        dump_node(out, ast, root, NULL, 0, opts);
}
