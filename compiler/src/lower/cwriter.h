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
const LayoutModel *cw_model(const Cw *w);
void cw_write(Cw *w, FILE *out);                             /* sections in CwSec order, FP_CONTRACT pragma first */
void cw_set_tyctx(Cw *w, TyCtx *tc);                        /* ctype: ADT names and layout checks */
TyCtx *cw_tyctx(const Cw *w);
void cw_set_unit_path(Cw *w, const char *canon);            /* canonical unit path for mg_unit_path */
const char *cw_unit_path(const Cw *w);

#endif
