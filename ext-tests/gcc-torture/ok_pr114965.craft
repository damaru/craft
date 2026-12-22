// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr114965.c
// tags: portable c89 needs-libc
// c-note: the switch+continue/break loop is restructured with if/continue/
// c-note: break at the same points; the ptr parameter is copied to a local
// c-note: for dereference reads and increments in unsafe.
extern "C" {
    fn abort() -> void;
}
fn foo(x: ptr const c_char) -> void {
    var xp: ptr const c_char = x;
    var a: c_char = '0' as c_char;
    while (true) {
        var ch: c_char = 0;
        unsafe {
            ch = *xp;
        }
        if (ch == ('_' as c_char) || ch == ('+' as c_char)) {
            a = ch;
            unsafe {
                xp = xp + 1;
            }
            continue;
        }
        break;
    }
    if (a == ('0' as c_char) || a == ('+' as c_char)) {
        abort();
    }
}
fn main() -> i32 {
    var sarr: [2]c_char = ['_' as c_char, 0];
    foo((&sarr[0]) as ptr const c_char);
    return 0;
}
