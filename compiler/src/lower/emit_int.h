#ifndef SC_LOWER_EMIT_INT_H
#define SC_LOWER_EMIT_INT_H

/* Internal convention shared by the M6c1 SIR emitters (c10..c40).
   The public entry points live in lower/emit.h; this private header defines
   the unit-level Emit state and the small helper API the modules share. */

#include "base.h"
#include "base/arena.h"
#include "base/diag.h"
#include "base/intern.h"
#include "base/srcmap.h"
#include "lower/cconst.h"
#include "lower/chelp.h"
#include "lower/cint.h"
#include "lower/cnames.h"
#include "lower/ctype.h"
#include "lower/cwriter.h"
#include "lower/emit.h"
#include "lower/layout.h"
#include "lower/lower.h"
#include "lower/mangle.h"
#include "lower/names.h"
#include "lower/restrict.h"
#include "lower/view.h"
#include "sema/tcfg.h"
#include "sema/types.h"
#include "sir/intrin.h"

/* One unit's emitter state.  `cw` is the writer receiving output; a relaxed
   unit (Q203) has a second writer in `strict_cw` (also `cw_strict`), which
   the unit emitter swaps in for that pass.  The c10 type/name helpers use the
   field names first listed below; the c17..c35 per-kind emitters use the
   aliases documented under "aliases".
   `org` is the origin of the statement or terminator whose expression is
   being rendered: the statement emitters (c28) and terminator emitters
   (c26) set it before calling a rvalue or call emitter, so a run-time check
   can report the source position of its site.
   The per-function arrays (local_used, label_used, param_hoist) are filled
   by emit_fn_analyze/emit_fn_begin and are valid until emit_fn_end. */
struct Emit {
    /* c10 naming/type helpers */
    Cw *cw;                      /* current writer */
    Cw *strict_cw;               /* Q203 strict writer, NULL when strict */
    TyCtx *tc;                   /* type context for host queries */
    const SirUnit *unit;         /* unit being emitted */
    const SirBody *body;         /* body being emitted */
    const struct HirDef *fn;     /* definition of that body, or NULL */
    const struct Inst *inst;     /* current instance, or NULL */
    struct Mono *mono;           /* monomorphiser: em_ty applies substitution */
    Arena *arena;                /* string arena */
    Mangler *mg;                 /* mangler for item names */
    NameSet *hdr;                /* header-declared names for escaping */
    const LayoutModel *model;    /* target layout model */
    const TargetCfg *cfg;        /* target configuration */
    const struct LowerOpts *opts;

    /* names.c scratch for the current body: locals whose SafeC names collide
       get a deterministic index suffix after the first binding. */
    const void *name_body;
    struct {
        Sym sym;
        const char *name;
    } *name_loc;
    uint32_t nname_loc, capname_loc;

    Arena *a;                    /* string arena; the writer's arena when set */
    Cw *cw_main;                 /* the unit's own writer */
    Cw *cw_strict;               /* Q203 strict writer, NULL when strict */
    const LowerOpts *o;          /* options, target configuration */
    Diags *d;                    /* diagnostics (E410 and friends) */
    const SirUnit *u;            /* unit being emitted */
    const TyView *tv;            /* body's TyView, or NULL */
    const SirOrigin *org;        /* origin of the site being emitted */
    unsigned indent;             /* indentation level of em_printf (4 spaces each) */
    uint32_t ntmp;               /* per-function temporary counter */
    /* per-function analysis (c17) */
    uint8_t *local_used;         /* 1 when the local is read somewhere */
    uint32_t nlocal_used;
    uint8_t *label_used;         /* 1 when a terminator targets the block */
    uint32_t nlabel_used;
    uint8_t *param_hoist;        /* 1 when restrict.h hoisted a slice pointer */
    const char **hoist_name;     /* the hoisted pointer's C name */
    uint32_t nhoist;
    bool fn_volatile;            /* the function calls setjmp: locals volatile */
};

static inline Cw *emit_get_cw(Emit *e) { return e ? e->cw : NULL; }
static inline TyCtx *emit_get_tc(Emit *e) { return e ? e->tc : NULL; }
static inline Arena *emit_get_arena(Emit *e) {
    if (!e) return NULL;
    if (e->a) return e->a;
    if (e->arena) return e->arena;
    return e->cw ? cw_arena(e->cw) : NULL;
}

/* ---- unit type spelling (c17/c19 helper) ---- */

const Type *em_ty(const Emit *e, const Type *t);        /* mono_ty when mono set */

/* ---- low-level output and shared text helpers (emit_operand.c) ---- */

void em_printf(Emit *e, const char *fmt, ...);           /* one indented line in CW_FUNCS */
char *em_fmt(Emit *e, const char *fmt, ...);             /* arena-owned formatted string */
const char *em_file(Emit *e);                            /* C expr for the site's file name */
void em_line_col(Emit *e, unsigned *line, unsigned *col);/* site line and column */

/* Type classification helpers. */
IntKind em_int_kind(const Type *t);     /* IK_COUNT when t is not an integer/char kind */
bool em_is_int(const Type *t);          /* integer or char (uint32_t) */
bool em_is_bool(const Type *t);
bool em_is_float(const Type *t);
bool em_is_f32(const Type *t);
bool em_is_ptr(const Type *t);          /* ptr/ref/mut/own/gc */
bool em_is_void(const Type *t);
bool em_is_aggregate(const Type *t);    /* needs the braced zero initialiser? (informational) */
bool em_interior_mut(Emit *e, const Type *t);
bool em_is_plain_enum(Emit *e, const Type *t);   /* enum without payload storage */
Type *em_enum_underlying(Emit *e, const Type *enum_ty);

/* ---- places (emit_place.c) ---- */

const char *emit_place_text(Emit *e, const SirPlace *p);
const Type *emit_place_type(Emit *e, const SirPlace *p);
const char *emit_field_cname(Emit *e, const Type *adt, uint32_t idx);
const char *emit_variant_cname(Emit *e, const Type *en, uint32_t idx);
const char *emit_slice_ptr(Emit *e, const SirPlace *p);   /* pointer part of a slice place */

/* ---- operands and constants (emit_operand.c) ---- */

const char *emit_const_text(Emit *e, const CtVal *k, const Type *ty);
const char *emit_operand_text(Emit *e, const SirOperand *o);
bool emit_rv_use(Emit *e, const SirPlace *dst, const SirRvalue *rv);

/* ---- function frame (emit_fn.c) ---- */

void emit_fn_analyze(Emit *e, const SirBody *b);
bool emit_fn_local_used(const Emit *e, uint32_t idx);
bool emit_fn_label_used(const Emit *e, SirBlock blk);
const char *emit_local_cname(Emit *e, uint32_t idx);

/* Prototype / definition.  CNAME is the C identifier (NULL falls back to
   name_def(fn)); IS_STATIC gives internal linkage for instances and private
   items. */
void emit_fn_proto(Emit *e, const HirDef *fn, const SirBody *b, const char *cname, bool is_static);
void emit_fn_begin(Emit *e, const SirBody *b, const HirDef *fn, const char *cname, bool is_static);
void emit_fn_end(Emit *e);

/* ---- enum payload helpers shared with the aggregate emitter ---- */

const char *emit_enum_tag_ctype(Emit *e, const Type *enum_ty);
uint32_t emit_enum_variant_index(Emit *e, const Type *enum_ty, uint64_t disc);

#endif
