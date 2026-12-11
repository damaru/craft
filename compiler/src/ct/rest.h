#ifndef SC_CT_REST_H
#define SC_CT_REST_H

#include "base.h"
#include "syntax/ast.h"

typedef struct Sema Sema;
typedef struct CtCtx CtCtx;
typedef struct CtVal CtVal;
typedef struct HirDef HirDef;

/* Q167 rest parameters.  C is `token` (CT_REST_TOKEN: no per-argument
 * parse) or a refinement mapped to a ParseCat; CT_REST_NONE means the
 * declared type is not a rest category and normal type resolution applies. */
enum { CT_REST_TOKEN = -1, CT_REST_NONE = -2 };

/* A category restored from an interface when the parameter has no AST.  It is
 * stored in HirDef.flags2 bits 16..23 as CAT+2, so an unset field decodes to
 * CT_REST_NONE. */
#define CT_CAT_FLAGS(c)      ((((uint32_t)((int)(c) + 2)) & 0xffu) << 16)
#define CT_CAT_FLAGS_GET(f2) ((int)((((uint32_t)(f2)) >> 16) & 0xffu) - 2)

int         ct_cat_from_name(const char *name);
const char *ct_cat_name(int cat);

/* One argument of the call tail, before any parse. */
typedef struct CtRestArg {
    TokSlice toks;
    Pos pos;
    uint32_t hyg;
} CtRestArg;

bool ct_rest_is(const HirDef *param);
int  ct_rest_cat_ast(Sema *, const Node *ty);
int  ct_rest_cat(Sema *, const HirDef *param);
/* The category of ANY parameter type, rest or not: `token`, `expr`, ... */
int  ct_param_cat(Sema *, const HirDef *param);
void ct_rest_check(Sema *, HirDef *fn);

/* Parses each argument in the declared category and binds the slice to
 * PARAM in CX.  Returns NULL after an E605 when an argument does not parse. */
const CtVal *ct_rest_bind(CtCtx *, HirDef *param, const CtRestArg *, uint32_t n, Pos call);

/* Element-by-element splice into a sequence position of category CAT.
 * Elements are the parsed nodes bound at the call; an unparsed token
 * (`...token`) is parsed here in the position's element category.  TODO:
 * delegate to e04's sequence-splice machinery once splice_seq.h lands. */
int ct_rest_splice(Sema *, const CtVal *slice, int cat, Pos at, NodeList *out);

#endif
