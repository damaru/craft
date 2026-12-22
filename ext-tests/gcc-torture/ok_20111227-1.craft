// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20111227-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline/noclone dropped. short maps to c_short; (unsigned short) and
// c-note: (signed short) casts spelled with as c_ushort/c_short then as i32 for
// c-note: bar's int parameter. Global v accessed in unsafe.
var gv: c_short = 0 as c_short - 1 as c_short;
extern "C" {
    fn abort() -> void;
}
fn bar(a: i32) -> void {
    if (a != 0 - 1) {
        abort();
    }
    return;
}
fn foo(a: ptr c_short, t: i32) -> void {
    var ap: ptr c_short = a;
    unsafe {
        var r: c_short = *ap;
        if (t != 0) {
            bar(((r as c_ushort)) as i32);
        } else {
            bar(((r as c_short)) as i32);
        }
    }
    return;
}
fn main() -> i32 {
    unsafe {
        foo((&gv) as ptr c_short, 0);
    }
    return 0;
}
