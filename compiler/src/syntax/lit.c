#include "ast.h"

#include <stdio.h>
#include <stdlib.h>

bool lit_int_fits(const Node *n, unsigned bits, bool is_signed) {
    if (bits >= 64)
        return true;
    if (is_signed)
        return n->val <= (1ULL << (bits - 1)) - 1;
    return n->val <= (1ULL << bits) - 1;
}

bool lit_int_fits_neg(const Node *n, unsigned bits) {
    if (bits >= 64)
        return true;
    return n->val <= (1ULL << (bits - 1));
}

double lit_float_value(const Ast *ast, const Node *n) {
    return strtod(node_text(ast, n->name), NULL);
}

size_t lit_escape(FILE *out, const char *bytes, size_t n) {
    size_t w = 0;

    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)bytes[i];
        switch (c) {
        case '"': fputs("\\\"", out); w += 2; break;
        case '\\': fputs("\\\\", out); w += 2; break;
        case '\n': fputs("\\n", out); w += 2; break;
        case '\t': fputs("\\t", out); w += 2; break;
        case '\r': fputs("\\r", out); w += 2; break;
        default:
            if (c < 0x20 || c == 0x7f) {
                fprintf(out, "\\x%02x", c);
                w += 4;
            } else {
                fputc(c, out);
                w++;
            }
        }
    }
    return w;
}
