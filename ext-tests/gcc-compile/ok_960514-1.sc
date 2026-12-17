// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/960514-1.c
// tags: portable c89
// c-note: d->t[i] read and written through the pointers inside unsafe
// c-note: as (*d).t[i]; the i32 loop index indexes the arrays directly.
struct s {
    t: [5]c_ulonglong
}
fn f(d: ptr s, l: ptr c_ulonglong) -> void {
    for (var i: i32 = 0; i < 5; i += 1) {
        unsafe {
            (*d).t[i] = (*d).t[i] + l[i];
        }
    }
}
