// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr49145.c
// tags: portable c89 gcc-ext
// c-note: dg lines (untyped_assembly, -fpermissive) are dropped;
// c-note: the implicitly declared foo is an extern "C" fn taking
// c-note: ptr void and returning i32 (foo() in the for step is
// c-note: foo(null); foo(arg) is foo(&arg)). reads/writes of the
// c-note: var global i and dereferences of the local pointer are
// c-note: inside unsafe; func1 keeps its a/b ternary form.
var i: i32 = 0;
extern "C" {
    fn foo(p: ptr void) -> i32;
}
fn func1(a: i32, b: i32) -> i32 {
    var r: i32 = if (b != 0) { a } else { a / b };
    return r;
}
fn func2(a: c_uchar, b: i32) -> c_uchar {
    var r: c_uchar = if (b != 0) { a } else { b as c_uchar };
    return r;
}
fn func3(arg: i32) -> void {
    var iv: i32 = 0;
    unsafe {
        i = 0;
        iv = i;
    }
    while (iv != 10) {
        if (arg == 0) {
            var j: i32 = 0;
            var plocal: ptr i32 = null;
            for (j = 0; j < 5; j += 1) {
                var pv: i32 = 0;
                unsafe {
                    pv = *plocal;
                }
                var ap: ptr void = null;
                unsafe {
                    ap = (&arg) as ptr void;
                }
                var fc: i32 = foo(ap);
                var f1r: i32 = func1(arg, pv);
                var f2r: c_uchar = func2(f1r as c_uchar, fc);
                unsafe {
                    *plocal = f2r as i32;
                }
            }
        }
        var stepv: i32 = foo(null);
        unsafe {
            i = stepv;
            iv = i;
        }
    }
}
