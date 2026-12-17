// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921215-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: GNU nested functions p, q and r are lifted to top-level fns
// c-note: (SafeC has no nested functions or trampolines); foo is defined
// c-note: before its callers since SafeC has no forward declarations.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn foo() -> void {
}
fn rr() -> void {
    foo();
}
fn q(fp: () -> void) -> void {
    fp();
}
fn p(fp: (() -> void) -> void) -> void {
    fp(rr);
}
fn main() -> i32 {
    p(q);
    exit(0);
    return 0;
}
