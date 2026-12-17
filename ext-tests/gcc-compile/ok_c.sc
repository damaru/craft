// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/c.c
// tags: portable c89
// c-note: K&R definitions normalised; long long becomes c_longlong.
// c-note: a & ~b masked against a constant is tested with != 0 and
// c-note: the bitwise chain is parenthesised. The dg line is dropped.
fn foo(a: c_longlong, b: c_longlong) -> i32 {
    if ((a & (~b)) != (0 as c_longlong)) {
        return 1;
    } else {
        return 0;
    }
}
fn bar(a: c_longlong, b: c_longlong) -> i32 {
    if (((a & (~b)) & (87612378 as c_longlong)) != (0 as c_longlong)) {
        return 1;
    } else {
        return 0;
    }
}
