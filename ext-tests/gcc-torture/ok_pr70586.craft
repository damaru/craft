// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr70586.c
// tags: portable c89 needs-libc
// c-note: (3 >= h ^ 7) is sequenced with the comparison
// c-note: materialised as 0/1 before the xor.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
var b: c_short = 0;
var c: c_short = 0;
var d: c_short = 0;
fn foo(x: i32, y: i32) -> i32 {
    var cond: i32 = if (y == 0 || (x != 0 && y == 1)) { 1 } else { 0 };
    return if (cond != 0) { x } else { x % y };
}
fn bar() -> c_short {
    unsafe {
        var i1: i32 = foo(c as i32, f);
        f = foo(d as i32, 2);
        var g: i32 = foo(b as i32, c as i32);
        var h: i32 = foo(if (g > 0) { 1 } else { 0 }, c as i32);
        var t1: i32 = if (3 >= h) { 1 } else { 0 };
        var t2: i32 = t1 ^ 7;
        var t3: i32 = if (t2 <= foo(i1, c as i32)) { 1 } else { 0 };
        c = t3 as c_short;
        if (foo(e, 1) != 0) {
            return (a as c_short);
        }
        return 0;
    }
}
fn main() -> i32 {
    bar();
    return 0;
}
