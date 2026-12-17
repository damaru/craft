// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr92140.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa dropped; predicates on global c become
// c-note: ((c != 0) as i32) style terms; every f1..f14 body and the
// c-note: main loop are inside unsafe for the global accesses.
extern "C" {
    fn abort() -> void;
}
var c: c_char = 0 as c_char;
var v: i32 = 0;
fn f1() -> void { unsafe { v += ((c != (0 as c_char)) as i32); } }
fn f2() -> void { unsafe { v -= ((c != (0 as c_char)) as i32); } }
fn f3() -> void { unsafe { v += ((c == (0 as c_char)) as i32); } }
fn f4() -> void { unsafe { v -= ((c == (0 as c_char)) as i32); } }
fn f5() -> void { unsafe { v += (((c != (0 as c_char)) as i32) - 26); } }
fn f6() -> void { unsafe { v -= (((c != (0 as c_char)) as i32) - 26); } }
fn f7() -> void { unsafe { v += (((c == (0 as c_char)) as i32) - 26); } }
fn f8() -> void { unsafe { v -= (((c == (0 as c_char)) as i32) - 26); } }
fn f9() -> void { unsafe { v += (((c != (0 as c_char)) as i32) + 42); } }
fn f10() -> void { unsafe { v -= (((c != (0 as c_char)) as i32) + 42); } }
fn f11() -> void { unsafe { v += (((c == (0 as c_char)) as i32) + 42); } }
fn f12() -> void { unsafe { v -= (((c == (0 as c_char)) as i32) + 42); } }
fn f13(z: i32) -> void { unsafe { v += (((c == (0 as c_char)) as i32) + z); } }
fn f14(z: i32) -> void { unsafe { v -= (((c == (0 as c_char)) as i32) + z); } }
fn f15(n: c_uint) -> c_uint {
    return if (n != (0 as c_uint)) { 2 as c_uint } else { 1 as c_uint };
}
fn main() -> i32 {
    unsafe {
        for (var i: i32 = 0; i < 2; i += 1) {
            v = 15;
            if (i == 1) {
                c = 37 as c_char;
            }
            f1();
            if (v != 15 + i) { abort(); }
            f2();
            if (v != 15) { abort(); }
            f3();
            if (v != 16 - i) { abort(); }
            f4();
            if (v != 15) { abort(); }
            f5();
            if (v != 15 + i - 26) { abort(); }
            f6();
            if (v != 15) { abort(); }
            f7();
            if (v != 16 - i - 26) { abort(); }
            f8();
            if (v != 15) { abort(); }
            f9();
            if (v != 15 + i + 42) { abort(); }
            f10();
            if (v != 15) { abort(); }
            f11();
            if (v != 16 - i + 42) { abort(); }
            f12();
            if (v != 15) { abort(); }
            f13(173);
            if (v != 16 - i + 173) { abort(); }
            f14(173);
            if (v != 15) { abort(); }
            f13(-35);
            if (v != 16 - i - 35) { abort(); }
            f14(-35);
            if (v != 15) { abort(); }
        }
    }
    if (f15(0 as c_uint) != (1 as c_uint) || f15(1 as c_uint) != (2 as c_uint) || f15(371 as c_uint) != (2 as c_uint)) {
        abort();
    }
    return 0;
}
