// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40692.c
// tags: portable c89 needs-cpp
// c-note: the M1..M5 macros become plain fns m1..m5 (the 0xffff0000
// c-note: mask is built by a shift). &((struct A *)0)->f is the
// c-note: offset of f, which is 1 (char e precedes it); the null
// c-note: struct dereference is replaced by that offset. The UL
// c-note: suffix becomes a c_ulong literal.
struct A {
    e: c_char,
    f: c_char
}
fn m1(x: c_ulong) -> c_ulong {
    if ((x & (2 as c_ulong)) != (0 as c_ulong)) {
        return 2 as c_ulong;
    }
    return x & (1 as c_ulong);
}
fn m2(x: c_ulong) -> c_ulong {
    if ((x & (12 as c_ulong)) != (0 as c_ulong)) {
        return m1(x >> (2 as c_ulong)) << (2 as c_ulong);
    }
    return m1(x);
}
fn m3(x: c_ulong) -> c_ulong {
    if ((x & (240 as c_ulong)) != (0 as c_ulong)) {
        return m2(x >> (4 as c_ulong)) << (4 as c_ulong);
    }
    return m2(x);
}
fn m4(x: c_ulong) -> c_ulong {
    if ((x & (65280 as c_ulong)) != (0 as c_ulong)) {
        return m3(x >> (8 as c_ulong)) << (8 as c_ulong);
    }
    return m3(x);
}
fn m5(x: c_ulong) -> c_ulong {
    var mask: c_ulong = (65535 as c_ulong) << (16 as c_ulong);
    if ((x & mask) != (0 as c_ulong)) {
        return m4(x >> (16 as c_ulong)) << (16 as c_ulong);
    }
    return m4(x);
}
fn foo() -> c_long {
    var arg: c_ulong = (4096 as c_ulong) - (1 as c_ulong);
    var r: c_ulong = m5(arg);
    return r as c_long;
}
