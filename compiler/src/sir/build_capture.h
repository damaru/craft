#ifndef SC_SIR_BUILD_CAPTURE_H
#define SC_SIR_BUILD_CAPTURE_H

/* Internal interface between the closure builder (build_closure.c) and the
 * closure capture analysis (build_capture.c). Both files are part of borrowck;
 * nothing outside src/sir/ includes this header.
 *
 * `bld_capture_analyze` itself is declared in sirbuild.h (it is the one
 * shared entry point of the capture analysis). The closure kind helper is
 * private to the pair of files and lives here so build_closure.c does not
 * duplicate the TyView classification of spec/language.md §7.6, §9.5, Q84,
 * Q123. */

#include "sirbuild.h"

typedef enum BldClosureKind {
    BLD_CLOSURE_PLAIN,      /* capture-free literal: plain function value */
    BLD_CLOSURE_REF,        /* ref(a, fn): shared stack closure */
    BLD_CLOSURE_MUT,        /* mut(a, fn): exclusive stack closure */
    BLD_CLOSURE_OWN,        /* own(fn): owned escaping closure */
    BLD_CLOSURE_GC          /* gc(fn): GC escaping closure */
} BldClosureKind;

BldClosureKind bld_closure_kind(const Bld *b, const struct HirExpr *closure);

#endif /* SC_SIR_BUILD_CAPTURE_H */
