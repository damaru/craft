// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/gronk.c
// tags: portable c89
// c-note: dg -std=gnu89 dropped. K&R definition normalized; a is
// c-note: var because the body assigns to its parameter.

fn test_opt(var a: c_uint, b: c_uint) -> c_uint {
    a = a / b;
    if (a == 0) {
        a += 1;
    }
    return a;
}
