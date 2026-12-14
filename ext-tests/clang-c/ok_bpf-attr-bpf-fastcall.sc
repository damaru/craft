// source: refs/rust/src/llvm-project/clang/test/Sema/bpf-attr-bpf-fastcall.c
// tags: sema
// review: fixed E401 migration: 2 accesses wrapped in the statement form `unsafe { ... }`; var globals `ptr1`, `ptr2` kept mutable
// c-note: upstream expects a warning for the attribute on a variable and an
// error for bpf_fastcall(1). SafeC has no attributes, so those forms are
// dropped for an ok_ test; the valid shapes stay: a function and two
// function pointers of the same type assigned to each other in foo.
// main added (C has none).
fn func() -> void { }
type fty = () -> void;
var ptr1: fty = func;
var ptr2: fty = func;
fn foo() -> void {
    unsafe { ptr2 = ptr1; }
    unsafe { ptr1 = ptr2; }
}
fn main() -> i32 {
    foo();
    func();
    return 0;
}
