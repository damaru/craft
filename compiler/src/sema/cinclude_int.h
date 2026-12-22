#ifndef SC_SEMA_CINCLUDE_INT_H
#define SC_SEMA_CINCLUDE_INT_H

/* Internal interfaces of the cinclude translator (M2f f09, f10, f11).

   cinclude.h is the contract the resolver and the emitter see.  This header
   holds what the three translation files say to each other and what
   cinctool reads for its translated view:

     cmap_decls.c   C declarations -> foreign HirDefs (the §13.2/§13.3 names,
                    transparent aggregates, opaque types, enums, enum constants)
     cmacro.c       object-like macros -> `const` HirDefs by Q67
     cinclude.c     the orchestration: preprocess, parse, translate, partition
                    prelude-name skips, publish the untranslated list.

   The untranslated list carries a reason per name.  `CincResult` (cinclude.h)
   publishes only the parallel name and header arrays the resolver reports a
   use from; the reason is what cinctool prints and what tells a reader why a
   declaration or macro was refused. */

#include "base.h"
#include "sema/cdecl.h"
#include "sema/cinclude.h"
#include "sema/sema.h"

/* One declaration or macro the translation refused, with the reason.  `hdr`
   is the header name the cinclude wrote, `code` is the Craft diagnostic code
   that was raised for it (0 when no diagnostic was raised: an untranslated
   macro is an error only at its use, in M2g). */
typedef struct CIncUntr {
    Sym name;
    const char *kind;            /* "decl" or "macro" */
    const char *hdr;
    const char *why;
    unsigned code;
} CIncUntr;

typedef struct CIncUntrSet {
    CIncUntr *v;
    uint32_t n, cap;
} CIncUntrSet;

/* Appends one entry; the header and reason strings are copied into the Sema
   arena, so they live as long as the translation. */
void cinc_untr_add(Sema *s, CIncUntrSet *set, Sym name, const char *kind,
                   const char *hdr, const char *why, unsigned code);
void cinc_untr_free(CIncUntrSet *set);

/* ---- cmap_decls.c (f09) ---- */

/* A named Craft primitive as an HT_NAME, or NULL when `name` is not one. */
HirTy *cinc_prim_ty(Sema *s, const char *name);
/* The width and signedness of a Craft C-ABI integer primitive under `cfg`.
   False for a name that is not one (`void`, `f64`, ...). */
bool cinc_prim_width(const TargetCfg *cfg, const char *name, int *bits, bool *sgn);
/* An HX_INT literal, wrapped in unary minus for a negative value. */
HirExpr *cinc_int_expr(Sema *s, int64_t v, Pos at);
/* A CV_INT CtVal of `bits` bits, unsigned when `sgn` is false. */
struct CtVal *cinc_int_cval(Sema *s, int64_t v, int bits, bool sgn);

/* Translates the declarations of the parsed unit `u` and appends their
   foreign HirDefs to `out`.  Names with no Craft translation are appended to
   `untr` with the reason; a C struct or union with a vector member (Q202) is
   E402 at `at` and lands there too.  Returns 0. */
int cmap_decls(Sema *s, const TargetCfg *cfg, CUnit *u, const char *hdr,
               HirDefs *out, CIncUntrSet *untr, Pos at);
/* True when two cinclude-translated declarations of one Craft name describe
   the same C declaration (the multi-header duplicate case). */
bool cinc_same_decl(Sema *s, const HirDef *a, const HirDef *b);

/* ---- cmacro.c (f10) ---- */

/* Translates the object-like macros of `set` by Q67 and appends one DK_CONST
   per translated macro to `out`.  `ar` is scratch memory for the token runs;
   nothing it owns escapes into the defs.  `ice` is the parser's integer
   constant expression environment (enumerators and sizeof).  Macros that Q67
   does not translate are appended to `untr`. */
int cmacro_translate(Sema *s, const TargetCfg *cfg, const CMacroSet *set, Arena *ar,
                     const CICEEnv *ice, const char *hdr, HirDefs *out,
                     CIncUntrSet *untr, Pos at);

/* ---- cinclude.c (f11) ---- */

/* As cinclude_translate, and also hands back the untranslated list with the
   reason of each entry (cinctool's translated view). */
int cinclude_translate_full(Sema *s, const char *real, const char *name, bool quoted,
                            const SemaOpts *o, CincResult *out, CIncUntrSet *untr,
                            Pos at);

#endif
