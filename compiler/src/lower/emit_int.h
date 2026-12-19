#ifndef SC_LOWER_EMIT_INT_H
#define SC_LOWER_EMIT_INT_H

/* Private state shared by the M6c1 SIR emitters.  The public per-kind entry
   points stay in lower/emit.h and lower/restrict.h; this header defines the
   one Emit layout and the helpers the per-kind files share.  It is included
   only by the lower emitter sources. */

#include "base.h"
#include "base/arena.h"
#include "base/diag.h"
#include "lower/ctype.h"
#include "lower/cwriter.h"
#include "lower/emit.h"
#include "lower/intrin.h"
#include "lower/layout.h"
#include "lower/lower.h"
#include "lower/mono.h"
#include "lower/names.h"
#include "lower/restrict.h"
#include "lower/view.h"
#include "driver/ccdrv.h"
#include "driver/sumry.h"
#include "sema/generics.h"
#include "sema/reqs.h"
#include "sema/tc.h"
#include "sema/types.h"
#include "sir/sir.h"
#include "sir/tyview.h"

typedef struct EmitNote {
    const char *kind;
    const char *symbol;
    const char *name;
    const char *value;
} EmitNote;

struct Emit {
    const LowerOpts *opt;
    Cw *cw;                     /* active writer: normally cw_main, strict_cw in an instance */
    Cw *cw_main;
    Cw *strict_cw;
    Summary *sum;
    const CExport *exports;
    size_t nexports;
    const SirUnit *u;
    const HirUnit *hu;
    const SirBody *body;
    const HirDef *fn;
    const TyView *tv;
    SirBlock cur_block;
    bool have_block;
    Arena *a;
    Diags *d;
    Mono *mono;
    GenCtx *gen;
    TyCtx *tctx;
    Tc *tc;
    Sema *sema;
    const LayoutModel *model;
    const TargetCfg *cfg;
    const CcInfo *cc;
    bool line_directives;
    bool test_mode;
    bool bounds_checks;
    bool restrict_off;          /* --restrict=off (Q201) */
    const char *display_path;
    bool failed;
    int errors;
    uint32_t ntemp;
    EmitNote *notes;
    size_t nnotes, capnotes;
};

/* ---- shared helpers (emit_stmt.c / emit_term.c / emit_call.c / emit_hdrs.c) ---- */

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
bool emit_foreign_proto(Emit *e, const SirTerm *t, const HirDef *def);
bool emit_pub_import_proto(Emit *e, const HirDef *def);

/* ---- summary notes (sumry_note.c) ---- */

void sumry_note_start(Emit *e, const char *cname);
void sumry_note_call(Emit *e, const char *callee);
void sumry_note_cap(Emit *e, Cap c);
void sumry_note_foreign(Emit *e, const char *cname);

/* ---- statements (emit_stmt.c) ---- */

bool emit_sir_stmt(Emit *e, const SirStmt *s);
bool emit_sir_block(Emit *e, SirBlock b);
bool emit_sir_term(Emit *e, const SirTerm *t);
bool emit_rv_by_kind(Emit *e, const SirPlace *dst, const SirRvalue *rv);

/* ---- restrict prologue (restrict.c) ---- */

const char *restrict_qual(RestrictQual q);
const char *restrict_prologue_decl(Emit *e, const struct HirDef *fn,
                                   const Type *param_ty, const char *param_cname,
                                   uint32_t idx);

#endif
