// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr78748.c
// tags: portable c89 gcc-ext
// c-note: The -march=zEC12 dg option (s390 only) has no check-mode
// c-note: effect and is dropped. Both bodies are single dereference
// c-note: assignments inside unsafe; the ~ operands keep their C
// c-note: grouping with parentheses around the & operands.
fn foo(p: ptr i32, q: ptr i32) -> void {
    unsafe {
        *q = ((*p) & (~(*q)));
    }
}
fn bar(p: ptr i32, q: ptr i32) -> void {
    unsafe {
        *q = ((~(*p)) & (*q));
    }
}
