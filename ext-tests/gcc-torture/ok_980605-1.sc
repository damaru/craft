// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980605-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: __inline__ is dropped; #ifndef STACK_SIZE resolves to 200000
// c-note: and the unused stack array ar is dropped; global x is renamed
// c-note: gx; getval's x++ is sequenced as old value then increment in
// c-note: unsafe; sprintf comes from cinclude stdio.h with a named
// c-note: format array, and the global buf/global gx accesses are in
// c-note: unsafe; locals named f are renamed fv (f shadows fn f).
use io = cinclude("stdio.h");
const STACK_SIZE: i32 = 200000;
var gx: i32 = 1;
var buf: [10]c_char = [0, ..];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn dummy(x: i32) -> i32 {
    var y: c_long = ((x as f64) * 4711.3) as c_long;
    return y as i32;
}
fn getval() -> i32 {
    unsafe {
        var old: i32 = gx;
        gx = gx + 1;
        return old;
    }
}
fn f2(x: f64) -> i32 {
    var s: c_ushort = x as c_ushort;
    var a: i32 = getval();
    var b: i32 = getval();
    var c: i32 = getval();
    var d: i32 = getval();
    var e: i32 = getval();
    var fv: i32 = getval();
    var g: i32 = getval();
    var h: i32 = getval();
    var i: i32 = getval();
    var j: i32 = getval();
    return a + b + c + d + e + fv + g + h + i + j + (s as i32);
}
fn f() -> void {
    var fmt: [4]c_char = ['%' as c_char, 'd' as c_char, '\n' as c_char, 0];
    var a: i32 = getval();
    var b: i32 = getval();
    var c: i32 = getval();
    var d: i32 = getval();
    var e: i32 = getval();
    var fv: i32 = getval();
    var g: i32 = getval();
    var h: i32 = getval();
    var i: i32 = getval();
    var j: i32 = getval();
    var k: i32 = f2(17.0);
    var sum: i32 = a + b + c + d + e + fv + g + h + i + j + k;
    unsafe {
        io.sprintf((&buf[0]) as ptr c_char, (&fmt[0]) as ptr const c_char, sum);
    }
    if (sum != 227) {
        abort();
    }
}
fn main() -> i32 {
    f();
    exit(0);
    return 0;
}
