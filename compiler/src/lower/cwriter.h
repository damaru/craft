#ifndef SC_LOWER_CWRITER_H
#define SC_LOWER_CWRITER_H

#include "base.h"
#include "base/arena.h"
#include "base/srcmap.h"
#include "lower/layout.h"

/* A layout assertion uses sizeof/_Alignof/offsetof on the aggregate tag, which
   is only valid once the type is complete; so CW_CHECKS follows CW_TYPES. */
typedef enum { CW_INCLUDES, CW_TYPES_FWD, CW_TYPES, CW_CHECKS, CW_HELPERS, CW_FOREIGN, CW_PROTOS, CW_DATA, CW_FUNCS, CW_NSEC } CwSec;
typedef enum { LC_WIDTH, LC_SIZE, LC_ALIGN, LC_OFFSET } LchkKind;
typedef struct LayoutChk { unsigned id; LchkKind kind; char *c_expr; uint64_t expect; char *what; } LayoutChk;   /* what: type, target, text for E408; named to match hir.h's forward declaration */
typedef struct Cw Cw;

Cw *cw_new(Arena *a, const SrcMap *sm, const char *display_path, bool line_directives);
void cw_printf(Cw *w, CwSec s, const char *fmt, ...);
bool cw_once(Cw *w, const char *key);                        /* true the first time */
/* A key shared by every unit writer of one multi-unit build: a type
   definition, forward declaration or layout check lives once in the shared
   header, so the second unit that needs it must not emit it again. */
bool cw_once_shared(Cw *w, const char *key);
void cw_share_with(Cw *w, Cw *owner);                        /* share owner's keys */
void cw_include(Cw *w, const char *hdr, bool angle);         /* dedupe, keep first order */
void cw_line(Cw *w, CwSec s, Pos p);                         /* #line N "file" when it changes */
/* The path and 1-based line/column of p, for the file/line/col arguments a
   runtime bounds check reports.  file is never NULL. */
void cw_pos_loc(const Cw *w, Pos p, const char **file, unsigned *line, unsigned *col);
unsigned cw_layout_chk(Cw *w, LchkKind k, const char *c_expr, uint64_t expect, const char *what);  /* returns N */
const LayoutChk *cw_checks(const Cw *w, size_t *n);
Arena *cw_arena(const Cw *w);                              /* the writer's arena: expression text lives here */
void cw_set_model(Cw *w, const LayoutModel *m);            /* target widths for cint_get */
void cw_set_line_directives(Cw *w, bool on);               /* the #line switch */
void cw_set_fp_contract(Cw *w, bool on);                 /* #pragma STDC FP_CONTRACT ON (relaxed units, Q203) */
const LayoutModel *cw_model(const Cw *w);
void cw_write(Cw *w, FILE *out);                             /* sections in CwSec order, FP_CONTRACT pragma first */
/* A multi-unit build writes one shared header: every unit's includes, then
   its forward declarations, then its type definitions with layout checks,
   then its prototypes.  The phases stay separate so one unit's forward
   declarations precede another unit's definitions. */
/* skip is a header name not to repeat; the shared header must not include
   itself when each unit's include list is copied into it. */
void cw_write_includes(Cw *w, FILE *out, const char *skip);
void cw_write_fwd(Cw *w, FILE *out);
void cw_write_types(Cw *w, FILE *out);
void cw_write_protos(Cw *w, FILE *out);
void cw_set_tyctx(Cw *w, TyCtx *tc);                        /* ctype: ADT names and layout checks */
TyCtx *cw_tyctx(const Cw *w);
void cw_set_unit_path(Cw *w, const char *canon);            /* canonical unit path for mg_unit_path */
const char *cw_unit_path(const Cw *w);
/* Why the last emit_unit stopped ("" when it succeeded). The driver deletes a
   partial translation unit, so this is the only place the reason survives. */
void cw_set_emit_err(Cw *w, const char *msg);
const char *cw_emit_err(const Cw *w);
/* Multi-unit emission gives a pub const/var external linkage so another
   unit's reference reaches the one definition.  Off for single-unit builds,
   whose output stays byte-identical. */
void cw_set_pub_external(Cw *w, bool on);
bool cw_pub_external(const Cw *w);
/* In a multi-unit build every type definition, layout check and prototype
   lives once in the shared header, so a unit's own .c omits those sections
   and includes the header instead. */
void cw_set_shared_types(Cw *w, bool on);
/* True when the writer belongs to a real unit emission (EmitCx over HIR), so
   an ADT declaration is a HirDef with a unit; unit-test writers with fake
   declarations keep it off. */
void cw_set_hir_units(Cw *w, bool on);
bool cw_hir_units(const Cw *w);

#endif
