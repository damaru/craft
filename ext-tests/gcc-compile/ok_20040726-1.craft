// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040726-1.c
// tags: portable c89
// c-note: dg-skip-if for bpf dropped (target constraint). Nested ifs
// c-note: modeled as one combined guard (the early return and the
// c-note: tail store are identical, so flattening preserves behavior).
fn foo(a: i32, b: i32, c: i32, d: i32, e: i32, f: ptr i32) -> void {
    if (((a == 0) && (b == 0)) && ((c == 0) && (d == 0))) {
        unsafe {
            *f = e;
        }
        return;
    }
    unsafe {
        *f = e;
    }
}
