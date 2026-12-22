// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950221-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: The struct tag parsefile would collide with the global
// c-note: parsefile, so the struct is parsefile_s. The #ifdef
// c-note: STACK_SIZE branch is not taken, so filler uses the #else
// c-note: size 0x3000. parsefile is set to &basepf inside unsafe in
// c-note: main (item-level borrowing of a var global is E401).
// c-note: __builtin_strcpy becomes strcpy from cinclude <string.h>
// c-note: (dead branch: el is 0 and fd is nonzero). g1 falls off the
// c-note: end in C and is never called; it returns null here. 0xdeadbeefL
// c-note: is composed from 16-bit chunks (E313). register is dropped.
use strs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct parsefile_s { fd: c_long, buf: ptr c_char }
var basepf: parsefile_s = parsefile_s { fd: 0, buf: null };
var parsefile: ptr parsefile_s = null;
var filler: [12288]i32 = [0, ..];
var el: i32 = 0;
fn deadbeef_l() -> c_long {
    return (0xdead as c_long) * (65536 as c_long) + (0xbeef as c_long);
}
fn g1(a: i32, b: ptr i32) -> ptr c_char {
    var _s: i32 = a;
    var _t: i32 = 0;
    unsafe {
        *b = _t;
    }
    return null;
}
fn g2(a: c_long) -> i32 {
    if (a != deadbeef_l()) {
        abort();
    }
    exit(0);
    return 0;
}
fn f() -> void {
    var p: ptr c_char = null;
    var q: ptr c_char = null;
    var _q: ptr c_char = q;
    var i: i32 = 0;
    var something: i32 = 0;
    var _something: i32 = something;
    unsafe {
        if (((*parsefile).fd == (0 as c_long)) && (el != 0)) {
            var len: i32 = 0;
            var rl_cp: ptr c_char = g1(el, (&len) as ptr i32);
            strs.strcpy(p, rl_cp);
        } else {
            i = g2((*parsefile).fd);
        }
    }
    var _i: i32 = i;
}
fn main() -> i32 {
    unsafe {
        el = 0;
        parsefile = (&basepf) as ptr parsefile_s;
        (*parsefile).fd = deadbeef_l();
    }
    f();
    return 0;
}
