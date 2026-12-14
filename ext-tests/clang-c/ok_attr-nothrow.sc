// source: refs/rust/src/llvm-project/clang/test/Sema/attr-nothrow.c
// tags: sema attributes
// review: fixed added the missing main so the test also builds and runs
// c-note: expected-no-diagnostics upstream (PR42113: redeclaring a function
// with a nothrow exception spec must not assert). SafeC has no `nothrow`
// attribute and no bodiless declarations outside a compiler-provided unit, so
// each function is a single empty fn and the attribute is dropped.
fn PR42113a() -> void {
}

fn PR42113b() -> void {
}

fn PR42113c() -> void {
}

fn main() -> i32 {
    PR42113a();
    PR42113b();
    PR42113c();
    return 0;
}
