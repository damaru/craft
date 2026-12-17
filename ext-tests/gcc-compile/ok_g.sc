// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/g.c
// tags: portable c89
// c-note: dg -std=gnu89 dropped. K&R definition with implicit int
// c-note: return normalized.

fn foo(a: c_longlong, b: c_longlong) -> i32 {
    if (a == b) {
        return 0;
    }
    return 1;
}
