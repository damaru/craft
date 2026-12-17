// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020927-1.c
// tags: portable c89
// c-note: K&R empty parameter lists normalise to (); the bare return in
// c-note: bar and the fall-off-the-end of foo become return 0.
fn foo() -> i32 {
    var i: i32 = 0;
    var j: c_longlong = 0;
    while (true) {
        if ((j & (1 as c_longlong)) != (0 as c_longlong)) {
            i += 1;
        }
        j = j >> 1;
        if (j != (0 as c_longlong)) {
            return i;
        }
    }
    return 0;
}
fn bar() -> i32 {
    if (foo() != 0) {
        return 0;
    }
    return 0;
}
