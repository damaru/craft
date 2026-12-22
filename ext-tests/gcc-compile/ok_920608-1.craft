// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920608-1.c
// tags: portable c89 gcc-ext
// c-note: K&R definitions normalised. The INHIBIT_COMBINE block in bar
// c-note: is dropped (the macro is undefined, so C compiles it out).
// c-note: bar's implicit-int parameter is given the ptr i32 type the
// c-note: cast to short* in C implies. Uninitialised locals are zeroed.
fn foo(p: ptr i32) -> i32 {
    var x: i32 = 0;
    var a: i32 = 0;
    unsafe {
        a = p[0];
    }
    x = a + 5;
    a = -1;
    unsafe {
        p[0] = x - 5;
    }
    return a;
}
fn bar(p: ptr i32) -> i32 {
    var x: c_short = 0;
    var a: i32 = 0;
    unsafe {
        var sp: ptr c_short = p as ptr c_short;
        x = sp[1];
    }
    if ((x as i32) < 45) {
        return 1;
    }
    return 0;
}
