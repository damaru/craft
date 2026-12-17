// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr56799.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the unused stdio.h include is dropped. typedef unsigned
// c-note: short u16 becomes c_ushort. globals hi/lo are renamed
// c-note: ghi/glo and accessed inside unsafe; foo's pointer parameter
// c-note: is renamed sp. foo is defined before main (the C file
// c-note: defines it after main behind a declaration).
struct S_s { x: i32, y: i32 }
var ghi: i32 = 0;
var glo: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(sp: ptr S_s) -> i32 {
    var a: i32 = 0;
    var c: i32 = 0;
    var b: c_ushort = 0 as c_ushort;
    unsafe {
        a = (*sp).x;
    }
    b = a as c_ushort;
    if (b != (0 as c_ushort)) {
        unsafe {
            glo = 1;
            c = c + (*sp).y;
        }
    }
    b = (a >> 16) as c_ushort;
    if (b != (0 as c_ushort)) {
        unsafe {
            ghi = 1;
            c = c + (*sp).y;
        }
    }
    unsafe {
        c = c + (*sp).y;
    }
    return c;
}
fn main() -> i32 {
    var a: S_s = S_s { x: 65536, y: 1 };
    var r: i32 = foo((&a) as ptr S_s);
    var lov: i32 = 0;
    var hiv: i32 = 0;
    unsafe {
        lov = glo;
        hiv = ghi;
    }
    if (r == 2 && lov == 0 && hiv == 1) {
        exit(0);
    }
    abort();
    return 0;
}
