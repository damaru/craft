// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr71109.c
// tags: portable c89 gcc-ext
// c-note: The forward static void foo() declaration is dropped and foo is
// c-note: defined before bar with its three definition parameters. The call
// c-note: foo(bar, a) relies on the unspecified-args declaration: bar is
// c-note: passed as an integer through ((&bar) as ptr void) as i32 inside
// c-note: unsafe, and the missing third argument is the zero T. bar is
// c-note: defined after foo so no forward declaration is needed. Struct
// c-note: assignments of the globals a and c are inside unsafe; *b is read
// c-note: and written there.
struct S {
    g: i32,
    h: i32,
    i: c_schar,
    j: i32,
    k: c_schar,
    l: [4]i32
}
struct T {
    g: c_schar
}
var a: S = S { g: 0, h: 0, i: 0, j: 0, k: 0, l: [0, ..] };
var c: S = S { g: 0, h: 0, i: 0, j: 0, k: 0, l: [0, ..] };
var e: T = T { g: 0 };
var b: ptr i32 = null;
var d: i32 = 0;
fn foo(x: i32, y: S, var z: T) -> void {
    while (true) {
        if (z.g == (0 as c_schar)) {
            break;
        }
        unsafe {
            a = y;
            c = a;
            *b = *b | 6;
        }
        if (y.g != 0) {
            break;
        }
        z.g = (z.g - (1 as c_schar)) as c_schar;
    }
}
fn bar() -> void {
    while (true) {
        var dv: i32 = 0;
        unsafe {
            dv = d;
        }
        if (dv == 0) {
            break;
        }
        var kk: i32 = 0;
        var fbuf: [3]T = [T { g: 0 }, ..];
        var xf: i32 = 0;
        unsafe {
            xf = ((&bar) as ptr void) as i32;
        }
        var av: S = S { g: 0, h: 0, i: 0, j: 0, k: 0, l: [0, ..] };
        unsafe {
            av = a;
        }
        var zv: T = T { g: 0 };
        foo(xf, av, zv);
        while (true) {
            var evv: T = T { g: 0 };
            unsafe {
                evv = e;
            }
            fbuf[kk as usize] = evv;
            kk = kk + 1;
        }
    }
}
