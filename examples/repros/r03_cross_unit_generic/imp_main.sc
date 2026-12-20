// imp_main.sc — MINIMAL REPRO: cross-unit generic methods are not lowered.
//
// Build:  safec build examples/repros/r03_cross_unit_generic/imp_main.sc -o /tmp/r03
//
// Actual (buggy):
//   mybag.sc: error: E405: cannot build the body of instantiation 'new'
//   safec: error: E600-slice: call to generic function 'read' is not lowered yet
//   safec: error: ... link failed: unresolved symbol '...internal_use'
//
// Why this is the bug:
//   The SAME generic struct + methods work fine when they live in the SAME file
//   as the caller (see sig_push.sc / sig_rett.sc / sig_opt.sc, which all build).
//   The only difference here is that Bag comes from an imported unit
//   (`include("mybag.sc")`). Generic-method calls originating from an imported
//   unit are never monomorphized: the calling function's body fails to lower and
//   is not emitted, so the link step reports an unresolved symbol.
//
//   This is exactly why std/vec.sc's Vec(T) cannot be used at all — every Vec
//   method (push/pop/get/next/...) is a generic method on an imported type — and
//   why std/fmt.sc and std/io.sc fail (they call generics across module lines).
//
// Contrast (all BUILD + RUN): a generic struct/method/`where Copy(T)`/Option(T)
// return defined in the same unit as main. See r02_generics_baseline.sc.
use bag = include("mybag.sc");

fn main() -> i32 {
    return bag.internal_use();
}