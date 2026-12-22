// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68624.c
// tags: portable c89 needs-libc
// c-note: logical operators producing int values are materialised
// c-note: as 0/1.
extern "C" {
    fn abort() -> void;
}
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 1;
var f: i32 = 0;
var g: i32 = 0;
var h: i32 = 0;
var j: i32 = 0;
fn fn1() -> i32 {
    unsafe {
        var a: i32 = c;
        if (h != 0) {
            return 9;
        }
        var lb: i32 = if (c != 0 || b != 0) { 1 } else { 0 };
        g = lb % e;
        if (((g != 0 || f != 0) && b != 0)) {
            return 9;
        }
        e = d;
        c = 0;
        while (c > (0 - 4)) {
            c -= 1;
        }
        if (d != 0) {
            c -= 1;
        }
        j = c;
        return d;
    }
}
fn main() -> i32 {
    unsafe {
        fn1();
        if (c != (0 - 4)) {
            abort();
        }
        return 0;
    }
}
