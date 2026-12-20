// r04_index_access — the ONE remaining Vec blocker after the cross-unit
// generic-lowering fix (commit 39165dc).
//
// After that fix, Vec works for everything EXCEPT the index operator:
//   new / push / len / get / set / extend_from_slice / while / pop  -> all OK
//   v[i]  (IndexSat)                                                -> breaks
//
// Build:  safec build examples/repros/r04_index_access/main.sc -o /tmp/r04
//
// Actual (buggy):
//   safec: error: E600-slice: call to generic function 'push' is not lowered yet
// (the failing fn name varies — 'push'/'get'/'len'/'pop' — whichever generic
//  instantiation the mono pass hits after the index op corrupts its state.)
//
// Minimal trigger: any imported generic type indexed with `v[i]`. Without the
// index op the same program builds and runs (see vec_noidx: exit 0).
//
// Suspect: the Index/IndexSat operator desugar for an imported generic type
// registers/monomorphizes in a way that clobbers the monomorphization state for
// the type's other generic methods (lower/mono_subst.c, emit_call.c mono path).
use vec = include(std/vec.sc);

fn main() -> i32 {
    var v: vec.Vec(i32) = vec.Vec(i32).new();
    v.push(10);
    v.push(20);
    const x: i32 = v[1];   // <-- index op triggers the monomorphization corruption
    return x;
}