// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40321.c
// tags: portable c89 gcc-ext
// c-note: the GNU statement expression ({ struct X *tmp = a; ... })
// c-note: is sequenced as a plain swap block inside unsafe.
// c-note: a/b are var parameters because the swap assigns to them.
struct X {
    flag: i32,
    pos: i32
}
fn foo(var a: ptr X, var b: ptr X) -> i32 {
    while (true) {
        var fl: i32 = 0;
        unsafe {
            fl = (*a).flag;
        }
        if (fl != 0) {
            break;
        }
        unsafe {
            var tmp: ptr X = a;
            a = b;
            b = tmp;
        }
    }
    var ra: i32 = 0;
    var rb: i32 = 0;
    unsafe {
        ra = (*a).pos;
        rb = (*b).pos;
    }
    return ra + rb;
}
