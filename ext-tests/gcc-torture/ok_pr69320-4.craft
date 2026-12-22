// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr69320-4.c
// tags: portable c89 needs-libc needs-cpp
// c-note: stdlib.h exit/abort are declared in extern "C"; logical
// c-note: operators producing int values are materialised as 0/1.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a: i32 = 0;
var b: c_char = 0;
var d: c_char = 0;
var c: c_short = 0;
fn fn1(p1: i32, p2: i32) -> c_short {
    return if (p2 >= 2) { (p1 as c_short) } else if (p1 > p2) { (1 as c_short) } else { (0 as c_short) };
}
fn main() -> i32 {
    unsafe {
        var e: ptr i32 = (&a) as ptr i32;
        var f: ptr i32 = (&a) as ptr i32;
        b = 1;
        while ((b as i32) <= 9) {
            var lv: i32 = if (((*e) != 5) || ((d as i32) != 0)) { 1 } else { 0 };
            c = lv as c_short;
            var arg: i32 = if (((c as i32) != 0) || ((b as i32) != 0)) { 1 } else { 0 };
            var rv: c_short = fn1(arg, a);
            *f = rv as i32;
            b = (((b as i32) + 1) as c_char);
        }
        if (((a as c_longlong)) != (1 as c_longlong)) {
            abort();
        }
        exit(0);
        return 0;
    }
}
