#ifndef SC_CONC_CONC_H
#define SC_CONC_CONC_H

#include "base.h"
#include "sema/hir.h"
#include "sema/types.h"
#include "sir/sir.h"

/* conc/conc structured concurrency typing & SIR lowering
 * (spec/concurrency.md §2-§6, Q112, Q125, Q126, Q142, Q162). */

enum {
    HK_CONC_SCOPE   = HK_EXT_BASE + 0,
    HK_CONC_TASK    = HK_EXT_BASE + 1,
    HK_CONC_SELECT  = HK_EXT_BASE + 2,
    HK_CONC_BARRIER = HK_EXT_BASE + 3
};

typedef struct ConcScope {
    HirExpr *timeout;
    HirBlock *body;
    const Type *body_ty;
    const Type *err_ty;
    bool has_result_start;
    uint32_t scope_id;
} ConcScope;

typedef struct ConcTask {
    bool is_spawn;
    HirExpr *operand;
    const Type *ret_ty;
    const Type *task_ty;
    uint32_t scope_id;
} ConcTask;

typedef struct ConcSelectArm {
    uint16_t op_kind; /* SelectOp from syntax/ast.h */
    HirPat *pat;
    HirExpr *op;
    HirExpr *body;
    HirScope *scope;
    Pos pos;
} ConcSelectArm;

typedef struct ConcSelect {
    ConcSelectArm *arms;
    uint32_t narms;
} ConcSelect;

typedef struct ConcBarrier {
    SirLocal token_local;
    uint32_t scope_id;
} ConcBarrier;

struct SemaPlugin;
extern const struct SemaPlugin conc_plugin;

void conc_register_types(void);
void conc_register_sir(void);
void conc_register_emit(void);
void conc_register_all(void);
void conc_register_const(void);

#endif
