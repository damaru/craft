// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/conv_tst.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the ID_1/2/3 macros become f64 const items. unsigned/int
// c-note: globals ui/si are var globals written and read inside
// c-note: unsafe. K&R definitions normalised; conv_i1 has only a
// c-note: comment body. The literal 2400000000 is held in a u64 local
// c-note: and cast to c_uint (E313). printf via cinclude stdio.h;
// c-note: main falls off the end in C, return 0 added. The dg lines
// c-note: are dropped.
use io = cinclude("stdio.h");
const ID_1: f64 = 2400000000.0;
const ID_2: f64 = 1.7;
const ID_3: f64 = -1.7;
var ui: c_uint = 0;
var si: i32 = 0;
fn conv_i1() -> void {
}
fn conv_i2() -> void {
    unsafe {
        ui = ID_2 as c_uint;
        si = ID_2 as i32;
    }
}
fn conv_i3() -> void {
    unsafe {
        si = ID_3 as i32;
    }
}
fn conv_1(d: f64) -> void {
    unsafe {
        ui = d as c_uint;
    }
}
fn foo(u: c_uint) -> f64 {
    return u as f64;
}
fn main() -> i32 {
    var big64: u64 = 2400000000;
    var big: c_uint = big64 as c_uint;
    var u1: c_uint = 0;
    var s1: i32 = 0;
    io.printf("%lf\n", foo(big));
    conv_i1();
    unsafe {
        u1 = ui;
        s1 = si;
    }
    io.printf("%lf, %u, %d\n", ID_1, u1, s1);
    conv_i2();
    unsafe {
        u1 = ui;
        s1 = si;
    }
    io.printf("%lf, %u, %d\n", ID_2, u1, s1);
    conv_i3();
    unsafe {
        u1 = ui;
        s1 = si;
    }
    io.printf("%lf, %u, %d\n", ID_3, u1, s1);
    conv_1(ID_1);
    unsafe {
        u1 = ui;
        s1 = si;
    }
    io.printf("%lf, %u, %d\n", ID_1, u1, s1);
    conv_1(ID_2);
    unsafe {
        u1 = ui;
        s1 = si;
    }
    io.printf("%lf, %u, %d\n", ID_2, u1, s1);
    conv_1(ID_3);
    unsafe {
        u1 = ui;
        s1 = si;
    }
    io.printf("%lf, %u, %d\n", ID_3, u1, s1);
    return 0;
}
