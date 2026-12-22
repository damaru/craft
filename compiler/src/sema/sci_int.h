#ifndef SC_SEMA_SCI_INT_H
#define SC_SEMA_SCI_INT_H

/* Internal API of the `.crafti` interface subsystem (M2c).  `interface.h` is the
   public surface; this header is the seam shared by `sci_ty.c`, `sci_write*.c`,
   `sci_read.c`, `stale.c`, `exports.c` and `build_order.c`.

   Types are written as one canonical s-expression each:

     (err)                     HT_ERR
     (hole)                    HT_HOLE
     (prim i32)                a primitive named by the prelude
     (name "REL" Name T...)    a declared item; REL is the defining module's
                               root-relative path ("" when it has none)
     (ctor ref T...)           a builtin constructor
     (anon T T...)             HT_NAME with no resolved definition; first
                               child is `inner`, the rest are `args`
     (array TERM T)            [N]T; TERM is a const term
     (slice T)                 []T
     (tuple T...)              (T, ...)
     (fn (T...) R)             (T, ...) -> R
     (result T E)              T or E; `_` when E is absent
     (const T)                 const T
     (param Name)              a generic or const parameter
     (life Name) / (life static)
     (value TERM)              a const-expression argument
     (typeof TERM)             typeof(e); writers must not emit this (M3
                               replaces it before an interface is written)

   Const terms (array lengths, const arguments):

     _                         no term
     <decimal>                 integer literal magnitude
     true | false
     (char N)                  character scalar
     (var Name)                local / generic / const parameter
     (ref "REL" Name)          top-level item
     (ty T)                    a type used as a value
     (un OP TERM)              unary expression; OP is the lexer token code
     (bin OP TERM TERM)        binary expression
     (as T TERM)               cast
     (opaque)                  anything else, kept as HX_ERR on read

   Reading allocates HirTy/HirExpr in the context arena and reports malformed
   records as E114 through `ctx->d` when it is set. */

#include "base.h"
#include "arena.h"
#include "diag.h"
#include "hir.h"
#include "sema.h"
#include "sexp.h"
#include "interface.h"

typedef struct SciCtx {
    Sema *s;
    Arena *a;            /* arena for built nodes and HIR; usually s->arena */
    Module *mod;         /* interface's own unit, NULL when unknown */
    HirScope *params;    /* generic/lifetime parameters visible to a type */
    Diags *d;            /* diagnostic sink for read errors, or NULL */
    FileId file;         /* source id used for read diagnostics */
} SciCtx;

/* Canonical type conversion.  `sci_ty_to_sexp` never returns NULL; a NULL type
   becomes `_`.  `sci_ty_from_sexp` returns NULL for `_`. */
SexpNode *sci_ty_to_sexp(SciCtx *, const HirTy *);
HirTy    *sci_ty_from_sexp(SciCtx *, const SexpNode *);

/* Const-term conversion, shared by type lengths, enum values and const
   initialisers.  A NULL term is written as `_` and read back as NULL. */
SexpNode *sci_term_to_sexp(SciCtx *, const HirExpr *);
HirExpr  *sci_term_from_sexp(SciCtx *, const SexpNode *);

/* Interface name references.  `sci_module_rel` returns the stored display path
   of a module ("" when there is none); `sci_resolve_name` resolves a name
   relative to the context's unit, its imports and the prelude. */
const char *sci_module_rel(const Module *);
HirDef     *sci_resolve_name(SciCtx *, const char *rel, Sym name);

/* The extra configuration-hash inputs the writer and `sci_stale` must agree
 * on: `cc` (target_cc_canon), `fp-flags` (cc_canon_fp at `fp_mode`) and
 * `test`.  The values live in the Sb buffers until the caller frees them. */
uint32_t sci_config_extras(Sema *, int fp_mode, CfgKV kv[3], Sb *cc, Sb *fp);

/* content hashes used by the interface writer and the staleness rules
   (sci_hash.c); the configuration hash itself is M2's iface_config_hash */
char *iface_path_for(const Sema *s, const Module *m);   /* build_order.c */
int   sci_write_ct_records(SciCtx *, const HirUnit *, Sb *);   /* sci_write_ct.c */
void sci_source_hash(const void *p, size_t n, char out[65]);
void sci_iface_hash(const void *p, size_t n, char out[65]);
void sci_item_hash(const char *kind, const char *name, const char *sig, char out[65]);
void sci_export_abi_hash(const void *p, size_t n, char out[65]);

#endif
