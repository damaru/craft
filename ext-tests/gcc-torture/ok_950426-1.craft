// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950426-1.c
// tags: portable c89 needs-libc
// c-note: Struct tag tag becomes S426. Var global accesses and field
// c-note: accesses through p1 are inside unsafe. foo takes str
// c-note: because its char * argument is unused. (p1->m2[i])++ is
// c-note: sequenced: old pointer is kept for strlen, then the stored
// c-note: pointer is incremented by 1. "123" is a local c_char array
// c-note: so its address can be stored in m2.
use strs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct S426 { m1: i32, m2: [5]ptr c_char }
var s1: S426 = S426 { m1: 0, m2: [null, null, null, null, null] };
var p1: ptr S426 = null;
var i: i32 = 0;
fn func1(p: ptr i32) -> i32 {
    unsafe {
        return *p;
    }
}
fn foo(s: str) -> void {
    var _s: str = s;
}
fn main() -> i32 {
    var pm: ptr i32 = null;
    var old: ptr c_char = null;
    unsafe {
        s1.m1 = 0 - 1;
        p1 = (&s1) as ptr S426;
        pm = (&((*p1).m1)) as ptr i32;
    }
    if (func1(pm) == 0 - 1) {
        foo("ok");
    } else {
        abort();
    }
    unsafe {
        i = 3;
    }
    var lit123: [4]c_char = [('1' as c_char), ('2' as c_char), ('3' as c_char), (0 as c_char)];
    unsafe {
        s1.m2[3] = (&lit123[0]) as ptr c_char;
        old = (*p1).m2[i];
        (*p1).m2[i] = old + 1;
    }
    if (strs.strlen(old) == (3 as usize)) {
        foo("ok");
    } else {
        abort();
    }
    exit(0);
    return 0;
}
