// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr69320-2.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: stdlib.h exit/abort are declared in extern "C"; the empty
// c-note: asm volatile memory barrier is dropped; the C pointer
// c-note: global c keeps its name; a trailing return 0 follows
// c-note: abort for the checker.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a: i32 = 0;
var c: ptr i32 = null;
var d: i32 = 0;
var e: i32 = 0;
var g: i32 = 0;
var f: i32 = 0;
var b: c_short = 0;
fn fn1() -> i32 {
    unsafe {
        var h: i32 = if (d != 10) { 1 } else { 0 };
        if (h == 10) {
            var ip: ptr i32 = null;
            a = 0;
            while (a < 7) {
                while ((*ip) != 0) {
                }
                a += 1;
            }
        } else {
            b = ((e / h) as c_short);
            return f;
        }
        c = (&h) as ptr i32;
        abort();
        return 0;
    }
}
fn main() -> i32 {
    fn1();
    exit(0);
    return 0;
}
