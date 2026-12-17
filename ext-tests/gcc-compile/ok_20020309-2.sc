// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020309-2.c
// tags: portable c89
// c-note: the typedef union becomes a named union A_u. The for loop
// c-note: becomes while (true) with the *y test sequenced; y is a var
// c-note: parameter because the loop steps it. Union reads and the *y
// c-note: dereference are inside unsafe.
union A_u {
    d: f64,
    ll: c_longlong
}
fn foo(x: A_u, var y: ptr ptr A_u, z: A_u) -> void {
    while (true) {
        var yp: ptr A_u = null;
        unsafe {
            yp = *y;
        }
        if (yp == null) {
            break;
        }
        var cond: bool = false;
        unsafe {
            cond = (x.ll == (262 as c_longlong)) && ((*yp).d == z.d);
        }
        if (cond) {
            break;
        }
        unsafe {
            y = y + 1;
        }
    }
}
