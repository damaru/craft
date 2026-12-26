#ifndef SC_SEMA_HIR_H
#define SC_SEMA_HIR_H

#include "base.h"
#include "arena.h"
#include "intern.h"
#include "srcmap.h"

typedef struct Node Node;  typedef struct Ast Ast;   /* syntax/ast.h */
typedef struct Sema Sema;                       /* sema/sema.h */
typedef struct EmbedRec EmbedRec;
typedef struct CincRec CincRec;
typedef struct CincXlate CincXlate;
typedef struct LayoutChk LayoutChk;
typedef struct ImportRec ImportRec;
typedef struct Type Type;                       /* sema/types.h, typeck (hash-consed, const Type*); NULL until then */
typedef struct HirDef HirItem;                  /* consumer alias: an item is a HirDef with an item DefKind */
typedef struct HirDef HirLocal;                 /* consumer alias: DK_LOCAL / DK_PARAM HirDef */
typedef struct CtVal CtVal;                     /* ct/value.h */
typedef struct ConstTerm ConstTerm;             /* sema/types.h */
typedef struct HirUnit HirUnit;   typedef struct HirDef HirDef;   typedef struct HirScope HirScope;
typedef struct CincCanon CincCanon;
typedef struct HirTy HirTy;       typedef struct HirExpr HirExpr; typedef struct HirStmt HirStmt;
typedef struct HirPat HirPat;     typedef struct HirBlock HirBlock;  typedef struct Module Module;

typedef enum DefKind {
    DK_NONE, DK_PRIM, DK_CTOR,                  /* builtin primitive types, builtin type constructors (ref mut own gc ptr slice slice_mut str dyn_*) */
    DK_STRUCT, DK_ENUM, DK_UNION, DK_ALIAS, DK_VARIANT, DK_FIELD,
    DK_FN, DK_CTFN, DK_METHOD, DK_FOREIGN_FN, DK_FOREIGN_TYPE,
    DK_CONST, DK_VAR, DK_REQ, DK_REQ_OP, DK_SATISFY, DK_LAW, DK_TEST,   /* DK_REQ.. recorded opaquely until generics/proof */
    DK_MODULE,                                  /* qualifier from use n = include/cinclude */
    DK_LOCAL, DK_PARAM, DK_TPARAM, DK_CPARAM, DK_LPARAM, DK_LABEL
} DefKind;

enum {  /* HirDef.flags */
    DF_PUB = 1, DF_UNSAFE = 2, DF_DIVERGES = 4, DF_INTRINSIC = 8, DF_PRELUDE = 16,
    DF_FOREIGN = 32, DF_CINCLUDE = 64, DF_HYGIENIC = 128, DF_GENERATED = 256,
    DF_MUTABLE = 512, DF_COMPTIME_ONLY = 1024, DF_REST = 2048, DF_EXPORT_C = 4096, DF_HIDDEN = 8192,
    DF_OUT = 16384, /* DK_TPARAM of a protocol: `out` output parameter */
    DF_USING = 32768, /* DK_PARAM / DK_LOCAL: scoped capability (`using` / `provide`) */
    DF_GHOST = 65536  /* DK_PARAM / DK_FIELD / DK_LOCAL / DK_CPARAM: erased ghost value/index */
};
enum { PR_PACKED = 1, PR_ALIGN = 2, PR_NON_EXHAUSTIVE = 4, PR_NO_COPY = 8, PR_COMPTIME_TYPE_ARGS = 16, PR_DYNAMIC = 32, PR_MUST_CONSUME = 64 };

typedef enum DefState { DS_DECLARED, DS_SIG_RESOLVING, DS_SIG_DONE, DS_BODY_RESOLVING,
                        DS_BODY_DONE, DS_EVALUATING, DS_VALUE_DONE, DS_TYPE_RESOLVING, DS_TYPE_DONE, DS_ERROR } DefState;

typedef struct { HirDef **v; uint32_t n; } HirDefs;
typedef struct { HirTy **v; uint32_t n; } HirTys;
typedef struct { HirExpr **v; uint32_t n; } HirExprs;
typedef struct { HirStmt **v; uint32_t n; } HirStmts;

typedef struct { HirDefs params; /* DK_TPARAM/CPARAM/LPARAM */ struct HirConstraint { HirDef *req; HirTys args; Pos pos; } *where; uint32_t nwhere; } HirGenerics;

/* Q201/Q203 item pragma attributes, recorded for borrowck and lower. */
typedef struct HirAttrs { uint32_t flags; Sym section; Sym *features; uint32_t nfeatures; } HirAttrs;
enum { PA_INLINE = 1, PA_NOINLINE = 2, PA_COLD = 4, PA_HOT = 8, PA_NAKED = 16, PA_INTERRUPT = 32,
       PA_NO_RESTRICT = 64, PA_WEAK = 128, PA_USED = 256 };
enum { FPM_STRICT = 0, FPM_CONTRACT = 1, FPM_REASSOC = 2 };

struct HirDef {
    DefKind kind; uint32_t flags; DefState state;
    bool item_body_checked;                  /* item_type invoked check_item once */
    Sym name; Pos pos; uint32_t hyg; uint32_t seq;     /* seq: declaration order in its scope */
    HirUnit *unit; HirDef *parent;                         /* parent: enclosing type for variant/field/method, fn for param/local */
    const Node *ast;                                /* NULL for builtins and interface stubs */
    const Type *ty;                                            /* typeck */
    const char *cname;                              /* exact C spelling of a foreign type, when it differs from name */
    uint32_t slot;                                     /* DK_LOCAL/DK_PARAM: frame slot */
    union {
        struct { HirGenerics gen; HirDefs fields; HirScope *members; uint32_t pragmas; uint64_t align; const Node *inv_ast; } agg;   /* struct, union */
        struct { HirGenerics gen; HirDefs variants; HirScope *members; uint32_t pragmas; HirTy *underlying /* `: T` or NULL (Q200) */; } en;
        struct { HirTys payload; uint32_t tag; HirExpr *value /* `= e` or NULL */; uint64_t disc; bool has_disc /* filled by enum_discs (Q200) */; } variant;
        struct { HirTy *ty; HirExpr *default_expr; } field;
        struct { HirGenerics gen; HirTy *target; HirDef *head; } alias;    /* head: first non-alias def, set on SIG_DONE */
        struct { HirGenerics gen; HirDefs params; HirTy *ret; HirDef *self_ty; HirBlock *body;
                 uint32_t nslots; const char *cname; Sym ctor_of; } fn;       /* FN, CTFN, METHOD, FOREIGN_FN */
        struct { HirTy *ty; HirExpr *init; const CtVal *cval; } cnst;            /* CONST, VAR */
        struct { Module *mod; struct Exports *exp; } mod;
        struct { HirTy *ty; } local;
        struct { HirGenerics gen; HirDef *req; HirTys args; HirDefs ops; HirDefs laws; uint32_t may_dangle; } sat;     /* DK_SATISFY: protocol, argument tuple, bound ops, law lines; may_dangle: explicit pragma bitmask */
        struct { HirGenerics gen; HirTys prereqs; HirDefs ops; HirDefs laws; } req;               /* DK_REQ; ops are DK_REQ_OP defs */
        struct { HirGenerics gen; const Node *prop; Sym mode; } law;                               /* DK_LAW: proposition kept as AST for proof */
    } as;
    void *ext; uint32_t flags2;                    /* owned by the milestone that sets them (typeck for core data) */
    HirAttrs attrs;                                /* item pragmas (Q201) */
};

typedef enum HirTyKind {
    HT_ERR, HT_NAME,        /* def + args: prim, struct/enum/alias/ctor application (ref(a, T), &T and ^T are ctor ref/mut) */
    HT_ARRAY,               /* [N]T: len + elem */
    HT_SLICE, HT_TUPLE, HT_FN, HT_RESULT /* T or E */, HT_CONST /* const T */,
    HT_PARAM,               /* def is DK_TPARAM */
    HT_LIFE,                /* def is DK_LPARAM, or NULL for static */
    HT_HOLE, HT_VALUE,      /* HT_VALUE: a const-expression argument (also `R - 1` over const params, Q205) */
    HT_TYPEOF,              /* typeof(e) (Q199): operand in `expr`; typeck replaces the node in place by the resolved type */
    HT_REFINE,              /* { x: T | P(x) }: base in `inner`, binder in `refine_var`, pred in `expr` */
    HT_PROP                 /* prop(P): erased proof witness type, pred in `expr` */
} HirTyKind;
struct HirTy { HirTyKind kind; Pos pos; uint32_t hyg; HirDef *def; HirTys args; HirTy *inner; HirTy *inner2; HirExpr *len; HirExpr *expr /* HT_TYPEOF/HT_REFINE/HT_PROP */; Sym refine_var; const Node *ast; const Type *ty; bool variadic; /* HT_FN: a variadic function type */ };

typedef enum HirExprKind {     /* values; the field HirExpr.kind is uint32_t (Requirement 37) */
    HX_ERR, HX_INT, HX_FLOAT, HX_STR, HX_CHAR, HX_BOOL, HX_NULL, HX_DURATION,
    HX_LOCAL, HX_DEF,       /* resolved name of a local, or of an item/variant/foreign name */
    HX_QUAL,                /* resolved m.item or Type.member; def + via_alias */
    HX_MEMBER,              /* value.name, field or method decided by typeck */
    HX_TYPE,                /* a type used as a value or argument (neutral term elaborated as type) */
    HX_UNARY, HX_BINARY, HX_CAST, HX_INDEX, HX_SLICEOP, HX_CALL, HX_CLOSURE,
    HX_ARRAY, HX_STRUCTLIT, HX_TUPLE, HX_BORROW, HX_DEREF, HX_OR, HX_ORELSE, HX_TRY,
    HX_IF, HX_MATCH, HX_BLOCK, HX_SIZEOF, HX_ALIGNOF,
    HX_QUOTE,               /* only inside comptime fn bodies: token tree + cached templates */
    HX_CTVAL,               /* compile-time value produced by expansion or eval */
    HX_CTBYTES,             /* computed str / [N]u8 materialised as a static array (Q168) */
    HX_OTHER                /* forms resolved by name only; AstKind kept in.other */
} HirExprKind;              /* typeck core kinds start at HK_M3_BASE 0x100, extension kinds at HK_EXT_BASE 0x200 */
enum { HK_M3_BASE = 0x100, HK_EXT_BASE = 0x200 };

typedef struct HirLit {                         /* decoded by hir_build_expr.c from the parser's lit_* helpers */
    union { struct { uint64_t mag; uint8_t base; bool overflow; } i;     /* HX_INT: magnitude; sign is a unary minus node */
            struct { const char *text; } f;                              /* HX_FLOAT: source text, folded by ct_fold_float */
            struct { const uint8_t *p; size_t n; } s;                    /* HX_STR: decoded bytes, no NUL */
            uint32_t ch; uint64_t dur_ms; bool b; } u;
    Sym suffix;                                 /* literal type suffix, 0 if none */
} HirLit;
typedef struct HirArm { HirPat *pat; HirExpr *guard; HirExpr *body; HirScope *scope; Pos pos; } HirArm;   /* match arm */
typedef struct HirCapture { HirDef *var; int mode; Pos pos; } HirCapture;  /* mode: HCAP_COPY HCAP_MOVE HCAP_REF HCAP_MUT (§7.6 use [...]) */
enum { HCAP_DEFAULT, HCAP_COPY, HCAP_MOVE, HCAP_REF, HCAP_MUT };   /* HCAP_*: CAP_* is the parser's CaptureKind */

struct HirExpr { uint32_t kind; Pos pos; uint32_t hyg; const Node *ast; const Type *ty;
               HirDef *def; HirDef *via_alias; Sym name; uint32_t op; HirExpr *a, *b, *c; HirExprs list;
               HirTy *tyarg; HirTys tyargs; HirBlock *block; const CtVal *cval; uint32_t other;
               HirLit lit;                                       /* literal kinds */
               HirArm *arms; uint32_t narms;                     /* HX_MATCH, and HS_MATCH through.e */
               HirDefs params; HirTy *ret; HirCapture *caps; uint32_t ncaps; bool caps_written;   /* HX_CLOSURE: DK_PARAM defs carry pattern and type */
               Sym *fnames;                                      /* HX_STRUCTLIT: field name of list.v[i]; NULL for positional */
               const ConstTerm *cterm;                           /* Q205: typed const-argument expression term */
               const ConstTerm *const *ctargs; uint32_t nctargs; /* Q205: resolved const type arguments of a generic call */
               void *ext; uint32_t flags2; };                    /* owned by the milestone that sets them */

typedef enum { HASM_IN = 1, HASM_OUT, HASM_INOUT, HASM_LATEOUT, HASM_CONST } HirAsmOpKind;
enum {
    ASM_OPT_PURE            = 1u << 0,
    ASM_OPT_NOMEM           = 1u << 1,
    ASM_OPT_NOSTACK         = 1u << 2,
    ASM_OPT_PRESERVES_FLAGS = 1u << 3,
    ASM_OPT_READONLY        = 1u << 4,
    ASM_OPT_NORETURN        = 1u << 5,
    ASM_OPT_ATT_SYNTAX      = 1u << 6,
};
typedef struct HirAsmOp { uint8_t kind; bool is_phys; Sym reg; HirExpr *expr; Pos pos; } HirAsmOp;
typedef struct HirAsm { Sym tpl; Pos tpl_pos; bool has_tpl; HirAsmOp *ops; uint32_t nops; Sym *clobbers; uint32_t nclobbers; uint32_t opts; } HirAsm;

typedef enum HirStmtKind { HS_EXPR, HS_LET, HS_ASSIGN, HS_RETURN, HS_IF, HS_WHILE, HS_FOR, HS_MATCH,
                         HS_BREAK, HS_CONTINUE, HS_DEFER, HS_UNSAFE, HS_GOTO, HS_LABEL, HS_BLOCK,
                         HS_ITEM, HS_WHEN_CT /* lazy when inside comptime fn */, HS_ASM, HS_OTHER } HirStmtKind;
struct HirStmt { uint32_t kind; Pos pos; uint32_t hyg; const Node *ast; HirExpr *e; HirExpr *init; HirStmt *step; HirPat *pat;
               HirTy *ty; HirBlock *then, *els; HirStmts *kids; HirDef *def; uint32_t op; struct HirWhen *when; HirAsm *asm_s; void *ext; uint32_t flags2; };
struct HirBlock { HirScope *scope; HirStmts stmts; HirExpr *tail; Pos pos; };
typedef enum HirPatKind { HP_ERR, HP_WILD, HP_BIND, HP_LIT, HP_VARIANT, HP_CONST, HP_TUPLE, HP_STRUCT, HP_OR, HP_RANGE, HP_REF, HP_OTHER } HirPatKind;
struct HirPat { uint32_t kind; Pos pos; uint32_t hyg; const Node *ast; HirDef *def; HirExpr *lit, *lit2; HirPat **kids; uint32_t n; Sym *fnames; const Type *ty; void *ext; uint32_t flags2; };   /* fnames: HP_STRUCT field names */

struct HirUnit {
    Module *mod; FileId file; const Node *ast;
    HirScope *scope;                       /* SK_UNIT */
    HirDefs items; HirDefs hidden;           /* declaration order; private names for the interface */
    struct { Sym name; Pos pos; } *later; uint32_t nlater;     /* pass 0 */
    uint32_t pragmas; bool provided;     /* compiler-provided unit */
    struct EmbedRec *embeds; uint32_t nembeds;
    struct CincRec *cincs; uint32_t ncincs;                    /* cinclude records in source order (Q65) */
    struct CincXlate *cinx; uint32_t ncinx;                    /* translated C headers of this unit */
    CincCanon *cinc_canon;                    /* canonical declarations shared by this unit's cinclude headers */
    struct LayoutChk *layouts; uint32_t nlayouts;               /* Q146 */
    struct ImportRec *imports; uint32_t nimports;
    bool dynamic, comptime_float, test_mode; /* NF_DYNAMIC on NK_FILE; pragma(comptime_float); --test-mode */
    int fp_mode;                           /* FPM_* from pragma(fp(...)) (Q203) */
    bool failed;
};

HirDef  *hdef_new(Sema *, DefKind, Sym name, Pos, HirUnit *);
void     hdef_hyg(Sema *, HirDef *, const Node *);   /* Q152: stamp a def with its expansion origin */
HirTy   *hty_new(Sema *, HirTyKind, Pos);
HirExpr *hexpr_new(Sema *, HirExprKind, Pos);
HirExpr *hir_expr_clone(Sema *, const HirExpr *);
const char *hty_str(Sema *, const HirTy *, char *buf, size_t n);   /* diagnostics print form, aliases transparent */
HirDef  *hty_head(const HirTy *);                                      /* head def after alias expansion */
void   hir_dump_unit(Sema *, const HirUnit *, FILE *);               /* stable text, golden tests */

/* Small constructors/helpers added by sema for sema and later stages. */
/* HirScope is opaque elsewhere; its layout lives here so scope.c and resolve can share it. */
struct HirScope { HirScope *parent; int kind; Arena *arena; HirDef **v; uint32_t n, cap;
                  uint32_t *idx; uint32_t idx_cap;  /* lazy hash index when n >= 16 */
                  Module *owner; HirUnit *unit;
                  const Node *fn_ast;  /* enclosing fn item while its body is resolved, NULL outside */ };

struct ImportRec { Module *mod; Sym alias; bool cinc; Pos pos; };
struct Module {
    Sym name;                                   /* as written at the first import */
    const char *path;                           /* display path (root-relative, '/'-separated) */
    const char *real;                           /* canonical real path */
    const char *root;                           /* search root kind: "file", "include", "std" */
    const char *rel;                            /* path relative to the root */
    HirUnit *unit;
    struct Exports *exp;
    struct CincXlate *cinx;                     /* the cinclude translation a qualifier names */
    bool is_c, provided, in_std, loading, loaded;
    bool current;               /* verified current or rebuilt in this Sema session */
    bool exp_from_sci;          /* exp was populated from .crafti (with @inline/@sats) */
    bool rebuilt;               /* interface rewritten by ensure_current in this session */
    const char *mem_iface;      /* in-memory .crafti text when no_write_iface is active */
    size_t mem_iface_len;
};

HirArm    *hir_arm_new(Sema *, HirPat *, HirExpr *guard, HirExpr *body, HirScope *, Pos);
HirCapture *hir_capture_new(Sema *, HirDef *, int mode, Pos);
const char *hir_field_name(Sema *, Sym);


/* The canonical declaration of an imported name. `exports_from_sci` builds
   stub declarations in a separate stub unit; the generics stage's protocol, implementation
   and type tables are keyed by the source declarations of the imported unit
   (RS-1 `req_by_decl` identity), and the source unit is resolved whenever its
   interface is imported (modules_import). This maps a stub declaration to
   the source item with the same name and kind when the source unit has one,
   so a type or protocol resolved through the interface and one collected
   from source are the same `Decl`. */
/* True when two unit handles denote the same source module: a stub unit
   built by `exports_from_sci` and the module's source unit both carry the
   same `mod` pointer. Visibility and definition-site checks treat them as
   one unit. */
static inline bool hir_unit_same(const HirUnit *a, const HirUnit *b) {
    return a == b || (a && b && a->mod && a->mod == b->mod);
}

static inline const HirDef *genh_canon_def(const HirDef *d) {
    const HirUnit *u;
    const Module *m;
    uint32_t i;

    if (!d || !d->name)
        return d;
    u = d->unit;
    m = u ? u->mod : NULL;
    if (!m || !m->unit || m->unit == u || !m->unit->items.v)
        return d;
    for (i = 0; i < m->unit->items.n; i++) {
        const HirDef *s = m->unit->items.v[i];

        if (s && s->name == d->name && s->kind == d->kind)
            return s;
    }
    for (i = 0; i < m->unit->hidden.n; i++) {
        const HirDef *s = m->unit->hidden.v[i];

        if (s && s->name == d->name && s->kind == d->kind)
            return s;
    }
    return d;
}


#endif
