#ifndef SC_LOWER_CTYPE_H
#define SC_LOWER_CTYPE_H

#include "base.h"
#include "base/arena.h"
#include "lower/cwriter.h"
#include "sema/types.h"

/* The one place a Type becomes a C spelling. Every emitter uses this
   file, so a layout change lands in one place.

   Context: a Cw carries the TyCtx used for ADT names and layout checks, and
   the canonical unit path used by the mangler. Bind them once per unit with
   ctype_bind (a Cw without a TyCtx can still spell primitives, pointers,
   str and arrays; TY_ADT returns NULL). TY_VEC/TY_MASK are deferred: the
   target's SIMD_VECTOR_SIZE is not reachable through Cw, so ctype_of returns
   NULL for them and the caller reports the internal E600-slice form.

   ctype_of returns a type-id spelling (valid after sizeof, in a cast, or as
   an abstract declarator): "int32_t", "int32_t *", "int32_t [4]",
   "int32_t (*)(int32_t, double)".
   ctype_of_decl returns a declaration spelling with the name inserted:
   "int32_t a[4]", "int32_t (*f)(int32_t, double)", "struct {... } t".

   Aggregate contract (n10a extends this): TY_ADT spells as the mangled tag
   name. The definition the aggregate emitter writes must be
   `typedef struct <mangled> {... } <mangled>;` (union likewise), so both
   plain use and offsetof(<mangled>, f) are valid. ctype does not emit the
   body itself. TY_TUPLE is an anonymous `struct { T0 f0;... }` here. */

void ctype_bind(Cw *w, TyCtx *tc, const char *unit_canon);

const char *ctype_of(Cw *w, const Type *t);
const char *ctype_of_decl(Cw *w, const Type *t, const char *name);

/* n10a: the mangled C tag for a struct/union/enum ADT (the name used both as
   the C tag and as the typedef name), or NULL when the type is not an ADT or
   the Cw has no TyCtx. */
const char *ctype_adt_tag(Cw *w, const Type *t);

/* If `t` is an Atomic(T) ADT with a supported 1/2/4/8-byte payload, returns
   true and sets *bits to 8/16/32/64: the width of the sc_atomicN_t cell its
   C representation embeds. */
bool ctype_atomic_bits(Cw *w, const Type *t, unsigned *bits);

/* n10a: a named typedef for a tuple, emitted once into CW_TYPES as
   `typedef struct { T0 f0;... } <name>;` and returned. Use this wherever a
   tuple cannot be written inline - a function parameter or result, a struct
   field, or an array element. Returns NULL for a non-tuple or an element
   that cannot be spelled. */
const char *ctype_tuple_typedef(Cw *w, const Type *t);

/* Registers cw_layout_chk entries comparing the C compiler's view of
   cname_for_checks against the LayoutModel: LC_SIZE and LC_ALIGN always, and
   LC_OFFSET per field for a struct, union or tuple. cname_for_checks is a C
   expression naming the object or type (for an ADT, the mangled tag name).
   Nothing is registered when the type has no layout (vec/mask, dyn, param). */
void ctype_layout_checks(Cw *w, const Type *t, const char *cname_for_checks);

/* ---- lower SIR type layer (cty_*): D5 ----
   the HIR emitter above keeps ctype_of/ctype_of_decl unchanged; the SIR
   emitter uses the cty_* spellings: arrays are named struct wrappers, tuples
   have _0/_1 members, payload enums carry `tag` and `union u`, and [0]T and
   empty structs are one-byte structs. Helper type names are H-mangled. */

const char *cty_name(Cw *w, const Type *t);              /* type-id spelling; emits definitions once */
const char *cty_decl(Cw *w, const Type *t, const char *name);
const char *cty_adt_tag(Cw *w, const Type *t);          /* mangled tag/typedef name */
void cty_define(Cw *w, const Type *t);                  /* define an aggregate (dependency order) */
bool cty_define_all(Cw *w, const Type *const *roots, size_t n);
const char *cty_array_name(Cw *w, const Type *t);       /* wrapper typedef for TY_ARRAY */
const char *cty_slice_name(Cw *w, const Type *t);       /* TY_SLICE / TY_SLICE_MUT */
const char *cty_tuple_name(Cw *w, const Type *t);
const char *cty_closure_name(Cw *w, const Type *t);     /* REF/MUT/OWN/GC of TY_FN */
const char *cty_closure_fn_decl(Cw *w, const Type *fn, const char *name);

#endif
