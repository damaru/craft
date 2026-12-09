#ifndef SC_CT_CT_INT_H
#define SC_CT_CT_INT_H

/* Internal interfaces shared by the M2d compile-time files. */

#include "base.h"
#include "strbuf.h"
#include "ct.h"
#include "value.h"
#include "sema/hir.h"

struct CtCtx {
    Sema *sema;
    HirUnit *unit;
    HirScope *scope;
    uint32_t seq;
    uint64_t steps, budget;
    uint32_t depth, max_depth;
    HirDef *fn;                                 /* the function being interpreted */
    struct CtFrame { HirDef *fn; Pos call; } *frames;
    uint32_t nframes, capframes;
    bool trapping;                              /* a trap already reported */
    struct CtBind { HirDef *def; const CtVal *val; } *binds;
    uint32_t nbinds, capbinds;
    const CtVal *ret; bool returned, broke, continued;
};

struct CtCall { const CtIntrinsic *in; const CtVal *args; uint32_t nargs; Pos pos; };
struct CtArg { HirDef *param; const CtVal *val; };

CtVal *ctv_new(CtCtx *cx, CtKind k);
CtVal *ctv_int(CtCtx *cx, int64_t v, int bits, bool sgn);
CtVal *ctv_bool(CtCtx *cx, bool b);
CtVal *ctv_copy(CtCtx *cx, const CtVal *v);
bool   ctv_eq(const CtVal *a, const CtVal *b);
void   ctv_print(Sb *out, const CtVal *v);
const char *ctv_kind_name(CtKind k);

int ct_step(CtCtx *cx, Pos at);                 /* 1 when the budget is exhausted (E600 already reported) */
int ct_frame_push(CtCtx *cx, HirDef *fn, Pos call);
void ct_frame_pop(CtCtx *cx);
void ct_trap(CtCtx *cx, unsigned code, Pos at, const char *fmt, ...);

int ct_arith_bin(CtCtx *cx, uint32_t op, const CtVal *a, const CtVal *b, Pos at, CtVal **out);
int ct_arith_un(CtCtx *cx, uint32_t op, const CtVal *a, Pos at, CtVal **out);
int ct_cast(CtCtx *cx, const CtVal *v, int bits, bool sgn, Pos at, CtVal **out);

CtCtx *ct_ctx_new(Sema *, HirUnit *, HirScope *, uint32_t seq);
void   ct_ctx_free(CtCtx *);
void   ct_bind(CtCtx *, HirDef *, const CtVal *);
const CtVal *ct_lookup(CtCtx *, HirDef *);
uint32_t ct_bind_mark(CtCtx *);
void   ct_bind_release(CtCtx *, uint32_t mark);

int ct_eval_expr_ct(CtCtx *, const HirExpr *, const CtVal **out);
int ct_eval_stmt_ct(CtCtx *, const HirStmt *);
int ct_eval_block_ct(CtCtx *, const HirBlock *);
int ct_bind_pat(CtCtx *, const HirPat *, const CtVal *);
int ct_call_body(CtCtx *, HirDef *, const CtVal *args, uint32_t n, Pos call, const CtVal **out);
void ct_register_builtins(void);
void ct_register_target(void);

#endif
