// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58662.c
// tags: portable c89 needs-libc
// c-note: the volatile qualifier is dropped. The comma
// c-note: expression (0, 35536) is sequenced to 35536, converted
// c-note: to c_short for foo's parameter. The boolean argument
// c-note: (a == 0) and the b = e && c assignment go through if
// c-note: expressions. var global accesses are in unsafe.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var b: i32 = 0;
fn foo(p1: i32, p2: c_short) -> i32 {
    return p1 / (p2 as i32);
}
fn main() -> i32 {
    var e: c_char = 0;
    unsafe {
        var av: i32 = a;
        var p1v: i32 = if (av == 0) { 1 } else { 0 };
        d = foo(p1v, (35536 as c_short));
        e = (d % 14) as c_char;
        b = if (((e as i32) != 0) && (c != 0)) { 1 } else { 0 };
        if (b != 0) {
            abort();
        }
        return 0;
    }
}
