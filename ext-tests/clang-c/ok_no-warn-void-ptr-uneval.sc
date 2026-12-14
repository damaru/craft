// source: refs/rust/src/llvm-project/clang/test/Sema/no-warn-void-ptr-uneval.c
// tags: sema
// review: fixed added the missing main and recorded ISS-192 (sizeof does not lower)
// c-note: expected-no-diagnostics upstream: sizeof(*vp) on a void pointer is
// unevaluated and must not warn (a void value is not involved at run time).
// SafeC has no `void` object type to dereference and sizeof takes a type, so
// the unevaluated sizes are written as sizeof(void) (the pointee) and
// sizeof(ptr void) (the pointer), and the inner `typeof(*vp)` declaration is
// dropped because SafeC has no typeof. No sizeof form lowers yet
// (E600-slice HX_SIZEOF, ISS-192), so the program cannot build; main is
// added (C has none) so the shape links once it does.
fn foo(vp: ptr void) -> void {
    var s1: usize = sizeof(void);
    var s2: usize = sizeof(ptr void);
}

fn main() -> i32 {
    var p: ptr void = null;
    foo(p);
    return 0;
}
