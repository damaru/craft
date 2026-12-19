#ifndef SC_PROOF_FROM_HIR_H
#define SC_PROOF_FROM_HIR_H

/* HIR-to-Core translation interface.
 * This is the ONLY header under src/proof/ that includes sema/hir.h and
 * sema/types.h.
 *
 * Real HIR symbol mapping (compiler/src/sema/hir.h, sema/types.h):
 *   HirUnit       -> struct HirUnit (unit->defs, unit->fp_mode, unit->path)
 *   HirDef        -> struct HirDef (DK_FN, DK_CTFN, DK_METHOD, DK_LAW,
 *                    DK_REQ, DK_SATISFY, DK_STRUCT, DK_ENUM, DK_UNION,
 *                    DK_CONST, DK_VAR, DK_LOCAL, DK_PARAM, DK_TPARAM)
 *   HirExpr       -> struct HirExpr (HX_INT, HX_FLOAT, HX_STR, HX_CHAR,
 *                    HX_BOOL, HX_LOCAL, HX_DEF, HX_QUAL, HX_MEMBER, HX_UNARY,
 *                    HX_BINARY, HX_CAST, HX_INDEX, HX_SLICEOP, HX_CALL,
 *                    HX_ARRAY, HX_STRUCTLIT, HX_TUPLE, HX_BORROW, HX_DEREF,
 *                    HX_IF, HX_MATCH, HX_BLOCK, HX_SIZEOF, HX_ALIGNOF)
 *   HirStmt       -> struct HirStmt (HS_EXPR, HS_LET, HS_RETURN, HS_IF,
 *                    HS_WHILE, HS_FOR, HS_BREAK, HS_CONTINUE, HS_BLOCK,
 *                    HS_ASSIGN, HS_DEFER)
 *   HirPat        -> struct HirPat (HP_WILD, HP_BIND, HP_LIT, HP_VARIANT,
 *                    HP_TUPLE, HP_STRUCT, HP_OR)
 *   Type          -> struct Type (TY_PRIM, TY_STR, TY_PTR, TY_OWN, TY_GC,
 *                    TY_REF, TY_MUT, TY_SLICE, TY_SLICE_MUT, TY_ARRAY,
 *                    TY_TUPLE, TY_FN, TY_ADT, TY_PARAM, TY_VEC, TY_MASK)
 *   Enum disc     -> HirDef.as.en.underlying, HirDef.as.variant.disc/has_disc
 *   Law AST       -> HirDef.as.law.prop (const Node *), HirDef.as.law.mode
 *   FP pragma     -> HirUnit.fp_mode (FPM_STRICT, FPM_CONTRACT, FPM_REASSOC)
 */

#include "base.h"
#include "core.h"
#include "obl.h"
#include "pcx.h"
#include "sema/hir.h"
#include "sema/types.h"

typedef enum FromMode {
    FM_PROOF = 0,
    FM_TEST,
    FM_CONTRACT,
    FM_FACT
} FromMode;

typedef struct TrBinding {
    const HirDef *def;
    Sym name;
    VarId vid;
    CId ty;
} TrBinding;

typedef struct TrEnv {
    TrBinding *v;
    uint32_t n;
    uint32_t cap;
    Sym cur_fn;
} TrEnv;

void tr_env_init(TrEnv *env, Sym cur_fn);
void tr_env_free(TrEnv *env);
void tr_env_push(TrEnv *env, const HirDef *def, Sym name, VarId vid, CId ty);
const TrBinding *tr_env_find_def(const TrEnv *env, const HirDef *def);
const TrBinding *tr_env_find_name(const TrEnv *env, Sym name);

/* C.5 admissibility policy checks (policy.c). */
bool policy_check_type(ProofCx *pcx, const Type *t, FromMode m, Sym owner, Pos at);
bool policy_check_fn(ProofCx *pcx, const HirDef *fn, FromMode m, Pos at);
bool policy_check_expr(ProofCx *pcx, const HirExpr *e, FromMode m, Sym owner);

/* Type, expression, statement, pattern, proposition, and function translation. */
CId  tr_type(ProofCx *pcx, const Type *t, FromMode m, Sym owner, Pos at);
CId  tr_expr(ProofCx *pcx, const HirExpr *e, FromMode m, TrEnv *env);
CId  tr_stmt(ProofCx *pcx, const HirStmt *s, FromMode m, TrEnv *env);
CId  tr_pat(ProofCx *pcx, const HirPat *p, TrEnv *env);
CId  tr_prop(ProofCx *pcx, const HirExpr *e, TrEnv *env);
CId  tr_prop_node(ProofCx *pcx, const Node *n, TrEnv *env);
CFn *tr_fn(ProofCx *pcx, const HirDef *f, FromMode m);

/* Shared AST / discharge / proof-term helpers for collectors. */
Mode proof_parse_discharge(const ProofCx *pcx, const Node *disch,
                           const char **out_domain, const char **out_reason,
                           Sym *out_proof_fn);
CId  proof_ast_ty(ProofCx *pcx, const Node *ty_node, FromMode m, Sym owner);
CId  proof_ast_expr(ProofCx *pcx, const Node *n, FromMode m, TrEnv *env);
const char *proof_make_qname(ProofCx *pcx, const HirUnit *unit, Sym name);
CId  proof_build_proof_term(ProofCx *pcx, const HirUnit *unit, Sym proof_fn,
                            CId prop, Pos at);

/* Law & proof collectors. */
void collect_laws(ProofCx *pcx, const HirUnit *unit);

#endif
