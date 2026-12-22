#ifndef SC_CT_VALUE_H
#define SC_CT_VALUE_H

#include "base.h"
#include "strbuf.h"
#include "syntax/ast.h"
#include "sema/hir.h"

typedef enum CtKind { CV_VOID, CV_INT, CV_FLOAT, CV_BOOL, CV_CHAR, CV_STR, CV_BYTES, CV_ARRAY, CV_TUPLE,
                      CV_STRUCT, CV_ENUM, CV_SLICE, CV_TYPE, CV_TOKEN, CV_TOKBUF, CV_PROP } CtKind;
struct CtSpliceBind;
struct CtVal { CtKind k; int8_t bits; bool sgn; union { int64_t i; uint64_t u; double f; bool b; uint32_t ch;
    struct { const char *p; size_t n; } s;
    struct { const struct CtVal *v; size_t n; } arr;
    struct { const struct CtVal **v; size_t n, cap; } tokbuf;
    struct { const HirDef *def; const struct CtVal *v; size_t n; uint32_t variant; } agg;
    const HirTy *ty;
    struct { const Node *node; TokSlice toks; int cat; uint32_t hyg; Pos pos; HirScope *scope;
             const HirDef *fn; OriginId org; const struct CtSpliceBind *binds; size_t nbinds; } tok;
} as; };

/* printing for dumps (value.c) */
void ctv_print(Sb *out, const struct CtVal *v);
size_t ctv_seq_len(const struct CtVal *v);
const struct CtVal *ctv_seq_at(const struct CtVal *v, size_t i);
const char *ctv_kind_name(CtKind k);

#endif
