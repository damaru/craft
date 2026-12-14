// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-clear_cache.c
// tags: sema
// review: fixed main added and the two null pointers are locals (a bare null argument aborts the checker, ISS-172)
// c-note: expected-no-diagnostics upstream. The C test only checks that
// __clear_cache is a recognised builtin with a (void *, void *) signature, so
// the file is a definition of it. SafeC has no builtins: the same function is
// declared with ptr void parameters and an empty body. main added (C has none).
fn __clear_cache(a: ptr void, b: ptr void) -> void {
}

fn main() -> i32 {
    // A bare `null` call argument aborts the checker (ISS-172), so the two
    // null pointers are locals.
    var p: ptr void = null;
    var q: ptr void = null;
    __clear_cache(p, q);
    return 0;
}
