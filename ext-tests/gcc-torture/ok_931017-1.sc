// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931017-1.c
// tags: portable c89 needs-libc
// c-note: K&R definitions normalized to typed fn params; implicit int returns
// c-note: become i32. The top-level var v is borrowed only inside unsafe.
// c-note: do-while loops become while true with a break test at the end.
// c-note: *c = 'a' is unreachable (i is 0, so g returns b first) but kept.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var v: i32 = 0;
fn h1() -> i32 {
    return 0;
}
fn h2(e: ptr i32) -> i32 {
    unsafe {
        var pv: ptr i32 = (&v) as ptr i32;
        if (e != pv) {
            abort();
        }
    }
    return 0;
}
fn g(c: ptr c_char) -> i32 {
    var i: i32 = 0;
    var b: i32 = 0;
    while (true) {
        i = h1();
        if (i == -1) {
            return 0;
        } else if (i == 1) {
            var _t: i32 = h1();
        }
        if (i != 1) {
            break;
        }
    }
    while (true) {
        unsafe {
            var pv: ptr i32 = (&v) as ptr i32;
            b = h2(pv);
        }
        if (i != 5) {
            break;
        }
    }
    if (i != 2) {
        return b;
    }
    unsafe {
        *c = 'a' as c_char;
    }
    return 0;
}
fn f() -> void {
    var c: c_char = 0;
    var _r: i32 = g((&c) as ptr c_char);
}
fn main() -> i32 {
    f();
    exit(0);
    return 0;
}
