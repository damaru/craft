// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20081203-1.c
// tags: portable c89
// c-note: unsigned short is spelled c_ushort. inline is dropped to a
// c-note: plain fn. baz is declared extern "C". The global b read,
// c-note: the a store and the c loop assignments (var globals) are
// c-note: inside unsafe; b > d is widened to i32 and converted back
// c-note: through a 0/1 local. The hex constant 0x3D75D162 is kept as
// c-note: a hex literal. for (c = 0; c; c = 1) is rewritten as a
// c-note: while (true) loop reading c each iteration.
var a: c_ushort = 0;
var b: c_ushort = 0;
var c: c_ushort = 0;
extern "C" {
    fn baz(x: i32, y: i32) -> i32;
}
fn foo(x: c_ushort, y: c_ushort) -> c_ushort {
    if (y == (0 as c_ushort)) {
        return x;
    }
    return x / y;
}
fn bar() -> void {
    var d: i32 = 0x3D75D162;
    var bv: c_ushort = 0;
    var cond: c_ushort = 0;
    var res: c_ushort = 0;
    unsafe {
        bv = b;
    }
    if ((bv as i32) > d) {
        cond = 1;
    } else {
        cond = 0;
    }
    res = foo(cond, baz(0, 1) as c_ushort);
    unsafe {
        a = res;
        c = 0;
    }
    while (true) {
        var cv: c_ushort = 0;
        unsafe {
            cv = c;
        }
        if (cv == (0 as c_ushort)) {
            break;
        }
        unsafe {
            c = 1;
        }
    }
}
