// source: refs/rust/src/llvm-project/clang/test/Sema/ms-inline-asm-invalid-arch.c
// tags: sema ms-inline-asm
// review: ok
// c-note: upstream expects one error: MS-style inline assembly
// (`__asm nop`) is unsupported on powerpc64. SafeC has no inline
// assembly at all, so f keeps its signature with an empty body (the
// asm statement and its unsupported-arch error are dropped -- ok_
// must check clean). main is added for run mode (the C test has none)
// and calls f.
fn f() -> void {
}

fn main() -> i32 {
    f();
    return 0;
}
