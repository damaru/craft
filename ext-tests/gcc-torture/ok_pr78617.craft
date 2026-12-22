// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr78617.c
// tags: portable c89 needs-libc
// c-note: logical operators yielding int use explicit bool-to-i32 casts;
// c-note: the assignment (f = fn1() - 1000) inside the call argument is
// c-note: sequenced before the call; global accesses are in unsafe.
var a: i32 = 0;
var d: i32 = 1;
var f: i32 = 1;
extern "C" {
    fn abort() -> void;
}
fn fn1() -> i32 {
    unsafe {
        return (((a != 0) || ((1 >> a) != 0)) as i32);
    }
}
fn fn2(p1: i32, p2: i32) -> i32 {
    if (p2 >= 2) {
        return p1;
    } else {
        return p1 >> 1;
    }
}
fn fn3(p1: i32) -> i32 {
    unsafe {
        return d ^ p1;
    }
}
fn fn4(p1: i32, p2: i32) -> i32 {
    unsafe {
        var t: i32 = fn1() - 1000;
        f = t;
        var arg1: i32 = (((t != 0) || (p2 != 0)) as i32);
        var v2: i32 = fn2(arg1, p1);
        var cmp: bool = (((d == 0) as i32) > v2);
        return fn3(cmp as i32);
    }
}
fn main() -> i32 {
    if (fn4(0, 0) != 1) {
        abort();
    }
    return 0;
}
