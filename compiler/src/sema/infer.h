#ifndef SC_SEMA_INFER_H
#define SC_SEMA_INFER_H

#include "diag.h"
#include "sema/types.h"

typedef struct Infer Infer;
typedef struct InferOrigin { Pos at; const char *what; } InferOrigin;   /* not Origin: the parser's ast.h owns that name; what: "argument 2 of f", "return value",... */

Infer *infer_new(TyCtx *tc, Diags *d);
void infer_free(Infer *in);
bool infer_unify(Infer *in, const Type *a, const Type *b, InferOrigin o);    /* TyEq; E300 or E312; regions ignored */
const Type *infer_fresh(Infer *in, VarKind vk, Pos at, bool scheme);

typedef enum ObKind { OB_HAS_FIELD, OB_HAS_METHOD, OB_REQ, OB_INT_RANGE, OB_PLAIN_VALUE, OB_USER } ObKind;
typedef enum ObResult { OBR_SOLVED, OBR_STUCK, OBR_FAILED } ObResult;
typedef struct Oblig {
    ObKind k; Pos at;
    const Type *a, *b;                /* HAS_FIELD/METHOD: receiver, expected result; INT_RANGE: literal type, - */
    Sym name;                         /* field or method name */
    const void *req;                  /* OB_REQ: requirement decl */
    uint64_t mag; bool neg;           /* OB_INT_RANGE */
    const TargetCfg *cfg;             /* OB_INT_RANGE: target widths for usize/c_* */
    void *node;                       /* HirExpr* to patch on solve */
    /* Safety context of the tokens that created the obligation (Q58, §12.2).
       An obligation is solved after the walk that queued it, long after the
       `unsafe {... }` block it may have been written in has been left, so
       re-reading tc->in_unsafe at solve time answers a question about a
       different place in the program. Set by the creator, never by the
       solver; zero (false) for every kind that does not care. */
    bool in_unsafe;
} Oblig;
typedef ObResult (*ObHandler)(Infer *in, Oblig *o, void *user);
void infer_set_handler(Infer *in, ObKind k, ObHandler h, void *user);   /* typer: field/method; generics: OB_REQ */
void infer_defer(Infer *in, const Oblig *o);
void infer_solve(Infer *in);          /* retry deferred obligations to a fixed point */
void infer_finish(Infer *in);         /* default literals, run INT_RANGE (E313), report stuck (E311) */
size_t infer_nscheme(const Infer *in);  /* scheme variables left free (generics generalises) */

#endif
