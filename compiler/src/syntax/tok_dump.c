#include "tok.h"

#include <string.h>

#include "ast.h"
#include "lit.h"

static const char *kind_name(TokKind k) {
    switch (k) {
    case TK_EOF: return "eof";
    case TK_IDENT: return "ident";
    case TK_KW: return "kw";
    case TK_INT: return "int";
    case TK_FLOAT: return "float";
    case TK_DURATION: return "duration";
    case TK_CHAR: return "char";
    case TK_STRING: return "string";
    case TK_SPLICE: return "splice";
    case TK_PUNCT: return "punct";
    case TK_UNDERSCORE: return "underscore";
    }
    return "?";
}

/* The one spelling table for lexical token kinds, exposed to meta_tok.c
 * (§5.8 token_kind).  tok.h has no accessor and is outside this task. */
const char *tok_kind_name(TokKind k) {
    return kind_name(k);
}

size_t tok_dump(FILE *out, const Ast *ast, const Token *v, size_t n) {
    for (size_t i = 0; i < n; i++) {
        LineCol lc = srcmap_linecol(ast_srcmap(ast), (Pos){ v[i].file, v[i].lo });
        const char *text;

        switch (v[i].kind) {
        case TK_KW: text = kw_name((Kw)v[i].id); break;
        case TK_PUNCT: text = punct_name((Punct)v[i].id); break;
        case TK_UNDERSCORE: text = "_"; break;
        default: text = node_text(ast, v[i].sym);
        }
        fprintf(out, "%u:%u %s ", (unsigned)lc.line, (unsigned)lc.col,
                kind_name((TokKind)v[i].kind));
        if (v[i].kind == TK_STRING) {
            size_t len = 0;
            const char *bytes = intern_str(ast_interner(ast), v[i].sym, &len);

            lit_escape(out, bytes, len);
        } else {
            fputs(text, out);
        }
        if (v[i].kind == TK_INT || v[i].kind == TK_DURATION || v[i].kind == TK_CHAR)
            fprintf(out, " =%llu", (unsigned long long)v[i].val);
        if (v[i].flags & TF_RAW)
            fputs(" raw", out);
        if (v[i].flags & TF_BIGINT)
            fputs(" bigint", out);
        if (v[i].flags & TF_SPACE_BEFORE)
            fputs(" space", out);
        fputc('\n', out);
    }
    return n;
}
