// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr69320-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: stdlib.h exit/abort are declared in extern "C"; the global
// c-note: pointer e is null-initialised at item level and bound to
// c-note: &d inside main (item-level borrowing of a var global has
// c-note: no unsafe context); -1L is spelled -1.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a: i32 = 0;
var b: i32 = 0;
var d: i32 = 0;
var f: i32 = 0;
var c: c_char = 0;
var e: ptr i32 = null;
fn main() -> i32 {
    unsafe {
        e = (&d) as ptr i32;
        var g: i32 = 0 - 1;
        *e = g;
        c = 4;
        while ((c as i32) >= 14) {
            *e = 1;
            c = (((c as i32) + 1) as c_char);
        }
        f = if (a == 0) { 1 } else { 0 };
        *e = (*e) ^ f;
        var h: i32 = ~d;
        if (d != 0) {
            b = h;
        }
        if (h != 0) {
            exit(0);
        }
        abort();
        return 0;
    }
}
