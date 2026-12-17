// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr55832.c
// tags: portable c89
// c-note: the function-local union becomes a file-scope union U;
// c-note: a = { 0 } is U { i: 0 }. Uninitialised c is zero-filled.
// c-note: p = &a.s is taken inside unsafe; union reads, var
// c-note: globals and *p are inside unsafe; the d = 1 assignment
// c-note: inside the condition is sequenced.
union U {
    i: i32,
    s: c_ushort
}
var g: i32 = 0;
var b: i32 = 0;
fn foo() -> void {
    var a: U = U { i: 0 };
    var c: c_uchar = 0;
    var d: c_uchar = 0;
    var p: ptr c_ushort = null;
    unsafe {
        p = (&a.s) as ptr c_ushort;
    }
    var gv: i32 = 0;
    unsafe {
        gv = g;
    }
    if (gv != 0) {
        unsafe {
            a.i = a.i - 1;
        }
    }
    var bv: i32 = 0;
    unsafe {
        bv = b;
    }
    if (bv != 0) {
        d = 1 as c_uchar;
        var ai: i32 = 0;
        unsafe {
            ai = a.i;
        }
        if (ai < (d as i32)) {
            return;
        }
    }
    while (true) {
        var ai2: i32 = 0;
        unsafe {
            ai2 = a.i;
        }
        if (ai2 >= 15) {
            break;
        }
        var rhs: i32 = if ((d as i32) <= (c as i32)) { 1 } else { 0 };
        unsafe {
            b = b | rhs;
            a.i = a.i + 1;
        }
    }
    var pv: c_ushort = 0;
    unsafe {
        pv = *p;
    }
    if (pv == (0 as c_ushort)) {
        unsafe {
            g = 0;
        }
    }
}
