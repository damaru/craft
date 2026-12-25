#ifndef SC_LOWER_EMIT_INT_H
#define SC_LOWER_EMIT_INT_H

/* Private state shared by the lower SIR emitters (..c40). The public
   per-kind entry points stay in lower/emit.h and lower/restrict.h; this
   header defines the one Emit layout and the helpers the per-kind files
   share. It is included only by the lower emitter sources. */

#include "base.h"
#include "base/arena.h"
#include "base/diag.h"
#include "base/intern.h"
#include "base/srcmap.h"
#include "driver/ccdrv.h"
#include "driver/sumry.h"
#include "lower/cconst.h"
#include "lower/chelp.h"
#include "lower/cint.h"
#include "lower/cnames.h"
#include "lower/ctype.h"
#include "lower/cwriter.h"
#include "lower/emit.h"
#include "lower/intrin.h"
#include "lower/layout.h"
#include "lower/lower.h"
#include "lower/mangle.h"
#include "lower/names.h"
#include "lower/restrict.h"
#include "lower/view.h"
#include "sema/tc.h"
#include "sema/tcfg.h"
#include "sema/types.h"
#include "sir/intrin.h"
#include "sir/sir.h"
#include "sir/tyview.h"

struct GenCtx;
struct CheckCx;
struct SirBoundsPlan;

typedef struct EmitNote {
    const char *kind;
    const char *symbol;
    const char *name;
    const char *value;
} EmitNote;

/* One unit's emitter state. `cw` is the active writer: normally `cw_main`,
   or `strict_cw` while emitting a relaxed unit's generic instances (Q203).
   `o`/`opts` carry the lower options, `tc` is the TyCtx used by the /c17
   helpers, and `tc`'s richer sibling is `tctx` (TyCtx) while `sema_tc` is the
   type-checker query handle; the..c35 files use `sema_tc`/`tctx`.
   `org` is the origin of the statement or terminator whose expression is
   being rendered. Local/parameter analysis arrays are filled by
   emit_fn_analyze/emit_fn_begin and valid until emit_fn_end. */
struct Emit {
    /* writers and contexts */
    Cw *cw;
    Cw *cw_main;
    Cw *strict_cw;
    Cw *cw_strict;               /* alias for strict_cw used by  */
    TyCtx *tc;                   /* /c17 TyCtx */
    TyCtx *tctx;                 /*  TyCtx */
    Tc *sema_tc;                 /*  type-checker handle */
    Sema *sema;                  /* in-process Sema, when present */
    const LowerOpts *o;          /* options */
    const LowerOpts *opts;
    Diags *d;

    /* unit/body/instance */
    const SirUnit *u;
    const SirUnit *unit;
    const HirUnit *hu;
    const SirBody *body;
    const struct HirDef *fn;
    const struct Inst *inst;
    const TyView *tv;
    struct Mono *mono;
    struct GenCtx *gen;
    struct CheckCx *chk;
    bool (*discharged)(void *cx, uint32_t call_id);
    void *discharged_cx;
    Mangler *mg;
    NameSet *hdr;
    const LayoutModel *model;
    const TargetCfg *cfg;
    const CcInfo *cc;
    Summary *sum;
    const CExport *exports;
    size_t nexports;
    const struct HirDef **inl_defs;   /* imported inline bodies emitted locally */
    uint32_t ninl_defs;

    /* arenas and statements */
    Arena *a;
    Arena *arena;
    const SirOrigin *org;
    const struct SirBoundsPlan *bounds;
    Arena *bounds_arena;
    SirBlock cur_block;
    bool have_block;
    bool line_directives;
    bool test_mode;
    bool bounds_checks;
    bool restrict_off;           /* --restrict=off (Q201) */
    const char *display_path;
    bool failed;
    int errors;
    uint32_t ntmp;               /*  per-function temporary counter */
    uint32_t ntemp;              /*  per-unit temporary counter */
    EmitNote *notes;
    size_t nnotes, capnotes;
    unsigned indent;
    bool fn_volatile;            /* the function calls setjmp: locals volatile */
    bool drop_in_helper;         /* writing a drop-glue helper body into CW_DATA */
    void *drop_helpers;          /* emit_c.c lazy drop-glue helper list */

    /* names.c scratch for the current body */
    const void *name_body;
    struct {
        Sym sym;
        const char *name;
    } *name_loc;
    uint32_t nname_loc, capname_loc;

    /* per-function analysis */
    uint8_t *local_used;
    uint32_t nlocal_used;
    uint8_t *label_used;
    uint32_t nlabel_used;
    uint8_t *param_hoist;
    const char **hoist_name;
    uint32_t nhoist;
    const char **local_name;     /* per-local cached C name for this body */
    uint32_t nlocal_name;

    /* Trait-object thunk definitions queued while a function body is being
       written; flushed after the body closes so they never interleave. */
    char **dyn_pending;
    Cw **dyn_pending_cw;
    uint32_t ndyn_pending, capdyn_pending;

    /* Structured-CFG emission state for the current body (emit_struct.c). */
    void *stree;
    uint8_t *local_skip;         /* 1 = declaration suppressed, 2 = no zero init */
    uint32_t nlocal_skip;
    const char **inl_expr;       /* per-local inlined expression text */
    uint32_t ninl_expr;
    bool suppress_call_goto;     /* structured emitter owns call continuation */
};

static inline Cw *emit_get_cw(Emit *e) { return e ? e->cw : NULL; }
static inline TyCtx *emit_get_tc(Emit *e) { return e ? e->tc : NULL; }
static inline Arena *emit_get_arena(Emit *e) {
    if (!e) return NULL;
    if (e->a) return e->a;
    if (e->arena) return e->arena;
    return e->cw ? cw_arena(e->cw) : NULL;
}

/* ---- unit context lifecycle (emit_c.c) ---- */

/* Fills `e` for one unit: options and writers, the TyCtx, the monomorphiser
   and the summary. `cw` is the main writer and `strict_cw` the second writer
   for a relaxed unit's generic instances (NULL for a strict unit, Q203). */
void emit_unit_ctx_init(Emit *e, const LowerOpts *o, const SirUnit *u,
                        Arena *a, Cw *cw, Cw *strict_cw, Diags *d,
                        const LayoutModel *model);
void emit_unit_ctx_done(Emit *e);

/* ---- unit type spelling (/c19 helper) ---- */

const Type *em_ty(const Emit *e, const Type *t);
const char *em_type_name(Emit *e, const Type *t);
const char *em_type_decl(Emit *e, const Type *t, const char *name);

/* ---- low-level output and shared text helpers (emit_operand.c) ---- */

void em_printf(Emit *e, const char *fmt, ...);
char *em_fmt(Emit *e, const char *fmt, ...);
const char *em_file(Emit *e);
void em_line_col(Emit *e, unsigned *line, unsigned *col);

/* Type classification helpers. */
IntKind em_int_kind(const Type *t);
bool em_is_int(const Type *t);
bool em_is_bool(const Type *t);
bool em_is_float(const Type *t);
bool em_is_f32(const Type *t);
bool em_is_ptr(const Type *t);
bool em_is_void(const Type *t);
bool em_is_aggregate(const Type *t);
bool em_interior_mut(Emit *e, const Type *t);
bool em_is_gc_carrying(const Emit *e, const Type *t);
bool em_is_plain_enum(Emit *e, const Type *t);
Type *em_enum_underlying(Emit *e, const Type *enum_ty);

/* ---- places (emit_place.c) ---- */

const char *emit_place_text(Emit *e, const SirPlace *p);
const Type *emit_place_type(Emit *e, const SirPlace *p);
const char *emit_field_cname(Emit *e, const Type *adt, uint32_t idx);
const char *emit_variant_cname(Emit *e, const Type *en, uint32_t idx);
const char *emit_slice_ptr(Emit *e, const SirPlace *p);

/* ---- operands and constants (emit_operand.c) ---- */

const char *emit_const_text(Emit *e, const CtVal *k, const Type *ty);
const char *emit_operand_text(Emit *e, const SirOperand *o);
bool emit_rv_use(Emit *e, const SirPlace *dst, const SirRvalue *rv);

/* ---- function frame (emit_fn.c) ---- */

void emit_fn_analyze(Emit *e, const SirBody *b);
bool emit_fn_local_used(const Emit *e, uint32_t idx);
bool emit_fn_label_used(const Emit *e, SirBlock blk);
const char *emit_local_cname(Emit *e, uint32_t idx);
bool emit_fn_is_main(Emit *e, const HirDef *fn);
void emit_fn_proto(Emit *e, const HirDef *fn, const SirBody *b, const char *cname, bool is_static);
void emit_fn_begin(Emit *e, const SirBody *b, const HirDef *fn, const char *cname, bool is_static);
void emit_fn_end(Emit *e);
const char *emit_enum_tag_ctype(Emit *e, const Type *enum_ty);
uint32_t emit_enum_variant_index(Emit *e, const Type *enum_ty, uint64_t disc);

/* ---- shared helpers (emit_sir_stmt.c / emit_term.c / emit_call.c / emit_hdrs.c) ---- */

Sema *emitx_sema(Emit *e);
const char *emitx_type(Emit *e, const Type *t);
const char *emitx_operand(Emit *e, const SirOperand *o);
const char *emitx_place(Emit *e, const SirPlace *p);
const Type *emitx_place_type(Emit *e, const SirPlace *p);
bool emitx_place_present(const SirPlace *p);
const char *emitx_local(Emit *e, uint32_t id);
const char *emitx_block(Emit *e, SirBlock b);
const char *emitx_lit_i64(Emit *e, int64_t v, const Type *ty);
void emitx_trap_unreachable(Emit *e, Pos pos);
void emitx_trap_explicit(Emit *e, Pos pos, const SirOperand *msg);
void emitx_note(Emit *e, const char *kind, const char *symbol,
                const char *name, const char *value);
void emitx_error(Emit *e, unsigned code, Pos at, const char *fmt, ...);

/* ---- headers and configuration checks (emit_hdrs.c) ---- */

bool emit_headers(Emit *e);
bool emit_is_c99_name(Emit *e, const char *name);
void emit_config_layout_checks(Emit *e);
bool emit_term_call_impl(Emit *e, const SirTerm *t);
bool intrin_int_method_emit(Emit *e, const SirTerm *t, const HirDef *def);
void intrin_int_method_wrap(Emit *e, const SirCall *c, const char *dst);
bool emit_foreign_proto(Emit *e, const SirTerm *t, const HirDef *def);
bool emit_pub_import_proto(Emit *e, const HirDef *def);
bool emit_import_proto(Emit *e, const HirDef *def);

/* Flush queued trait-object thunk definitions (lower/vtable.c). */
void emit_dyn_flush(Emit *e);

/* ---- summary notes (sumry_note.c) ---- */

void sumry_note_start(Emit *e, const char *cname);
void sumry_note_call(Emit *e, const char *callee);
void sumry_note_cap(Emit *e, Cap c);
void sumry_note_foreign(Emit *e, const char *cname);

/* ---- statements and dispatch (emit_sir_stmt.c) ---- */

bool emit_sir_stmt(Emit *e, const SirStmt *s);
bool emit_sir_block(Emit *e, SirBlock b);
bool emit_sir_term(Emit *e, const SirTerm *t);

/* ---- structured CFG emission and expression helpers (emit_struct.c) ---- */
bool emit_struct_prepare(Emit *e, const SirBody *b);
bool emit_struct_emit(Emit *e);
void emit_struct_clear(Emit *e);
bool emit_struct_local_skipped(const Emit *e, uint32_t id);
bool emit_struct_local_nozero(const Emit *e, uint32_t id);
const char *emit_inline_expr(const Emit *e, uint32_t id);
const char *emit_binop_expr(Emit *e, const Type *rt, const Type *t0,
                            const Type *t1, uint8_t op, const char *l,
                            const char *r, const SirOperand *o0,
                            const SirOperand *o1, bool bare_bool);
const char *emit_unop_expr(Emit *e, const Type *rt, const Type *t0,
                           uint8_t op, const char *x, bool bare_bool);
bool emit_term_call_nogoto(Emit *e, const SirTerm *t);
bool emit_rv_by_kind(Emit *e, const SirPlace *dst, const SirRvalue *rv);
void emit_bounds_guards(Emit *e, SirBlock blk);

/* the whole-unit SIR emitter (emit_unit.c). Returns false when a
   construct could not be lowered; the reason is recorded in the diagnostics
   and `e->failed`. */
bool emit_sir_unit(Emit *e);

/* ---- restrict prologue (restrict.c) ---- */

const char *restrict_qual(RestrictQual q);
const char *restrict_prologue_decl(Emit *e, const struct HirDef *fn,
                                   const Type *param_ty, const char *param_cname,
                                   uint32_t idx);

/* ---- unit assembly, roots, worklist and CExport list (emit_unit.c) ---- */

bool emit_unit_run(Emit *e, LowerOut *out);
int emit_unit_lower(const LowerOpts *o, const SirUnit *u, Arena *a, Diags *d,
                    LowerOut *out);

#endif
