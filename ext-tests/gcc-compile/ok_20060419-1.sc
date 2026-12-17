// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20060419-1.c
// tags: portable c89
union y {
    a: i32,
    b: c_ushort
}
extern "C" {
    fn bar(u: c_ushort, v: y) -> void;
}
fn foo(check: i32) -> void {
    var x: y = y { a: 0 };
    var bv: c_ushort = 0;
    unsafe {
        if (check != 0) {
            x.b = 1 as c_ushort;
        } else {
            x.b = 2 as c_ushort;
        }
        bv = x.b;
    }
    bar(bv, x);
}
