#ifndef SC_SIR_SIR_H
#define SC_SIR_SIR_H

#include "base.h"
#include "arena.h"
#include "intern.h"
#include "srcmap.h"

/* Types owned by other milestones, named here only through pointers. */
typedef struct TyView TyView;                     /* tyview.h */
typedef const struct Type *SirTy;                 /* sema/types.h, typeck */
typedef const struct CtVal *SirConst;             /* ct/value.h, sema */

typedef uint32_t SirLocal, SirBlock, SirPt, SirLoan, HirId;   /* HirId = parser NodeId of the HIR node's `ast` (sema has no dense HIR id); synthetic typeck nodes use the NodeId of their nearest source ancestor */
#define SIR_NONE 0xFFFFFFFFu

typedef struct { Pos pos; HirId hir; const struct HirExpr *hexpr; uint32_t defer; uint8_t edge; } SirOrigin;  /* hexpr: the node itself (synthetic typeck nodes share a NodeId); defer: copy id or SIR_NONE */

typedef enum { PJ_FIELD, PJ_INDEX, PJ_DEREF, PJ_DOWNCAST } ProjKind;
enum { PJF_UNCHECKED = 1 };                       /* PJ_INDEX proven in bounds by the bounds pass */
typedef struct { uint8_t kind; uint8_t flags; uint32_t idx; SirLocal key; SirTy ty; } SirProj;     /* idx: field/variant; key: index local */
typedef enum { PB_LOCAL, PB_GLOBAL } PlaceBase;
typedef struct { uint8_t base; uint32_t id; uint32_t nproj; const SirProj *proj; } SirPlace;

typedef enum { SO_COPY, SO_MOVE, SO_CONST } SirOpKind;
enum { SOF_DESTRUCT = 1, SOF_REBORROW = 2 };       /* part move inside a consuming destructure; implicit reborrow of an exclusive view */
typedef struct { uint8_t kind, flags; SirPlace place; SirTy ty; SirConst k; const struct ConstTerm *cterm; } SirOperand;

typedef enum { SB_SHARED, SB_MUT, SB_MUT_2PHASE } SirBorrowKind;
typedef enum { SCK_NUMERIC, SCK_BORROW_TO_RAW, SCK_RAW_TO_BORROW, SCK_DYN, SCK_OTHER } SirCastKind;
typedef enum { SAG_STRUCT, SAG_TUPLE, SAG_ARRAY, SAG_VARIANT } SirAggKind;
typedef enum { RV_USE, RV_REF, RV_UNARY, RV_BINARY, RV_CAST, RV_AGG, RV_BOX, RV_LEN, RV_DISCR, RV_CLOSURE } RvKind;
typedef struct {
    uint8_t kind; uint8_t sub;                     /* SirBorrowKind / op / SirCastKind / SirAggKind */
    SirTy ty; uint32_t n; const SirOperand *ops;   /* operands (AGG, BINARY; CLOSURE: capture temps and by-value captures, all moved) */
    SirPlace place; SirLoan loan;                  /* REF, LEN, DISCR */
    uint8_t traced;                                /* BOX */
    uint32_t closure;                              /* CLOSURE: index into SirBody.closures */
} SirRvalue;

typedef enum { ST_ASSIGN, ST_STORAGE_LIVE, ST_STORAGE_DEAD, ST_DROP, ST_FREE, ST_CONSUME, ST_DEFER_ARM,
               ST_UNSAFE_BEGIN, ST_UNSAFE_END } SirStmtKind;              /* closed: no extension range */
typedef enum { DROP_SCOPE, DROP_TEMP, DROP_OVERWRITE, DROP_EXPLICIT, DROP_INSERTED, DROP_UNBOUND } SirDropKind;
typedef struct SirStmt {
    uint8_t kind, flags; SirOrigin org;            /* flags: SF_UNSAFE */
    union { struct { SirPlace dst; SirRvalue rv; } assign;
            struct { SirPlace place; uint8_t dk; } drop;
            SirPlace place; SirLocal local; uint32_t id; } u;
} SirStmt;

typedef enum { TM_GOTO, TM_SWITCH, TM_CALL, TM_RETURN, TM_TRAP } SirTermKind;   /* closed */
typedef enum { SW_IF, SW_WHILE, SW_CFOR, SW_MATCH, SW_FOR_ITER, SW_DEFER_ERR, SW_OTHER } SwitchOrigin;
typedef struct { int64_t value; SirBlock target; } SirCase;
typedef enum { CL_FN, CL_INDIRECT, CL_INTRINSIC } SirCalleeKind;
typedef struct { uint8_t kind; HirId decl; const struct HirDef *def; struct SirSig *sig; uint32_t ntargs; const SirTy *targs;
                 uint32_t ncargs; const struct ConstTerm *const *cargs;
                 SirOperand fnval; uint16_t intrinsic; uint8_t is_unsafe, diverges;
                 const struct HirAsm *asm_desc; const SirLocal *asm_outs; uint32_t nasm_outs; } SirCallee;   /* intrinsic: IntrinId */
typedef struct SirTerm {
    uint8_t kind, flags; SirOrigin org;
    union {
        SirBlock go;
        struct { SirOperand discr; uint32_t ncase; const SirCase *cases; SirBlock otherwise;
                 uint8_t origin_kind; HirId cond; HirId cond_whole; uint32_t loop; } sw;  /* cond: this test; cond_whole: the whole source condition (same as cond unless inside && / ||) */
        struct { SirCallee callee; uint32_t nargs; const SirOperand *args; SirPlace dest; SirBlock target;
                 uint32_t nact; const SirLoan *act; } call;                 /* target SIR_NONE: diverging */
        struct { uint8_t trap_kind; SirOperand msg; } trap;
    } u;
} SirTerm;

typedef struct { uint32_t nstmt; SirStmt *stmt; SirTerm term; SirPt first; uint8_t flags; } SirBlockData;  /* BF_LOOP_HEADER, BF_INSERTED */
typedef struct { SirTy ty; Sym name; uint16_t flags; Pos pos; HirId bind; uint8_t scope_kind; } SirLocalDecl;
typedef struct { uint8_t kind, flavor, two_phase; SirPlace place; SirPt reserve, activate; SirOrigin org; } SirLoanInfo;  /* reserve/activate set by loanflow_compute after the final sir_number */
typedef struct { const struct HirDef *decl; Sym name; SirTy ty; uint8_t is_var; Pos pos; } SirGlobal;   /* PB_GLOBAL id indexes SirBody.globals */
/* Structured region provenance recorded by the HIR -> SIR builder. The
   emitter uses it to recover structured C (if/else, while/for) directly
   instead of reconstructing joins from the CFG; blocks not covered stay on
   the flat goto/switch emitter. */
typedef enum { SREG_IF = 1, SREG_LOOP = 2 } SirStructKind;
typedef struct {
    uint8_t kind;                /* SirStructKind */
    uint8_t has_else;            /* SREG_IF: source had an else branch */
    uint8_t origin;              /* SwitchOrigin of the condition tests */
    SirBlock head;               /* SREG_IF: condition entry; SREG_LOOP: header */
    SirBlock thenb;              /* SREG_IF: then; SREG_LOOP: body */
    SirBlock elseb;              /* SREG_IF: else or SIR_NONE; SREG_LOOP: cont/step */
    SirBlock join;               /* SREG_IF: join; SREG_LOOP: SIR_NONE */
    SirBlock exit;               /* SREG_LOOP: exit; SREG_IF: SIR_NONE */
} SirRegion;
typedef struct SirBody {
    Sym name; HirId decl; Pos pos; uint32_t flags;           /* BODY_UNSAFE_FN, BODY_DIVERGES, BODY_GENERIC, BODY_CLOSURE */
    uint32_t nlocals, nargs; SirLocalDecl *locals;           /* _0 = return slot, 1..nargs = arguments */
    uint32_t nblocks; SirBlockData *blocks; SirBlock entry;
    uint32_t nloans; SirLoanInfo *loans; uint32_t npoints;
    const struct SirSig *sig; const TyView *tv;
    uint32_t nglobals; SirGlobal *globals;
    uint32_t nclosures; struct SirBody **closures;
    uint32_t ndefers; const struct SirDeferInfo *defers;    /* site, block, exit edge kinds, for diagnostics */
    uint32_t nregions; SirRegion *regions;    /* structured provenance; allocation arena-owned */
    Arena *arena;
} SirBody;
/* local flags */  enum { LF_ARG = 1, LF_RET = 2, LF_VAR = 4, LF_TEMP = 8, LF_OWNER = 16, LF_NEEDS_DROP = 32,
                           LF_COPY = 64, LF_EXCL_VIEW = 128, LF_GC_CARRYING = 256, LF_UPVAR = 512 };
/* loan flavors */ enum { LV_USER, LV_RECV, LV_INDEX, LV_ARG_REBORROW, LV_DEREF_CALL, LV_CAPTURE, LV_TASK_CAPTURE,
                           LV_GUARD, LV_TEMP_BORROW };
/* body flags */   enum { BODY_UNSAFE_FN = 1, BODY_DIVERGES = 2, BODY_GENERIC = 4, BODY_CLOSURE = 8 };
/* block flags */  enum { BF_LOOP_HEADER = 1, BF_INSERTED = 2 };
/* stmt flags */   enum { SF_UNSAFE = 1 };
typedef struct SirUnit {
    const struct HirUnit *unit;
    uint32_t nbodies; SirBody **bodies;              /* top-level bodies; closures hang off their parent */
    struct BodyFacts **facts;                        /* parallel to bodies; NULL for bodies built by sir_build_body */
    uint32_t ninline;                                /* imported pragma(inline) bodies */
    const struct HirDef **inline_defs;
    SirBody **inline_bodies;
} SirUnit;

SirBody *sir_body_new(Arena *a, Sym name, HirId decl, Pos pos, const TyView *tv);
SirLocal sir_new_local(SirBody*, SirTy, Sym name, uint16_t flags, Pos);
SirBlock sir_new_block(SirBody*);
void     sir_push_stmt(SirBody*, SirBlock, SirStmt);
void     sir_set_term(SirBody*, SirBlock, SirTerm);
SirLoan  sir_new_loan(SirBody*, SirLoanInfo);
void     sir_add_region(SirBody*, SirRegion);
void     sir_classify_locals(SirBody*);                 /* sets LF_* from the TyView */
uint32_t sir_number(SirBody*);                          /* assigns first/npoints; returns npoints */
uint32_t sir_succs(const SirBody*, SirBlock, SirBlock out[]);          /* cfg.c; out has room for ncase+1 */
void     sir_preds(const SirBody*, uint32_t **first, SirBlock **list); /* CSR */
void     sir_rpo(const SirBody*, SirBlock *order, uint32_t *n);
void     sir_mark_loop_headers(SirBody*);               /* back edges by DFS; sets BF_LOOP_HEADER */
SirPlace sir_place_local(SirBody*, SirLocal);
SirPlace sir_place_proj(SirBody*, SirPlace, SirProj);
SirLocal sir_place_root(const SirPlace*);
bool     place_overlaps(const SirPlace *a, const SirPlace *b);  /* prefix relation, index collapsed */
bool     place_through_deref(const SirPlace*, const TyView*, uint32_t *first_deref);
int      sir_verify(const SirBody*, FILE *err);         /* 0 ok; prints each problem */
void     sir_dump(FILE*, const SirBody*);               /* docs/sir.md format */

#endif /* SC_SIR_SIR_H */
