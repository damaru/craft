// source: refs/8cc/test/global.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect/expectl/expect_string macros are expanded by
// c-note: hand to abort-on-mismatch comparisons; print("...") is
// c-note: written as the printf of the same Testing text. The implicit
// c-note: int global defaultint is spelled i32. File-scope pointer
// c-note: initialisers (&val, "ABCD", &(int){9}) have no item-level
// c-note: form, so p1/s2/intp are var globals set in testmain inside
// c-note: unsafe, with the compound literal (int){9} as a named var
// c-note: vt9. All var-global reads/writes are sequenced in unsafe.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
const supper: str = "ABCD";
var defaultint: i32 = 0;
var val: i32 = 21;
var p1: ptr i32 = null;
var a1: [3]i32 = [0, 0, 0];
var a2: [3]i32 = [24, 25, 26];
var x1: i32 = 0;
var x2: i32 = 0;
var x3: i32 = 0;
var x4: i32 = 4;
var x5: i32 = 5;
var x6: i32 = 0;
var s1: [5]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 0];
var s2: ptr const c_char = null;
var l1: c_long = 8 as c_long;
var vt9: i32 = 9;
var intp: ptr i32 = null;
fn testmain() -> void {
    io.printf("Testing global variable ... ");;
    var g: i32 = 0;
    var gl: c_long = 0 as c_long;
    unsafe {
        p1 = (&val) as ptr i32;
        s2 = raw_ptr(supper) as ptr const c_char;
        intp = (&vt9) as ptr i32;
        defaultint = 3;
        g = defaultint;
    }
    if (((g) as i32) != ((3) as i32)) { abort(); };
    unsafe {
        g = val;
    }
    if (((g) as i32) != ((21) as i32)) { abort(); };
    unsafe {
        val = 22;
        g = val;
    }
    if (((g) as i32) != ((22) as i32)) { abort(); };
    unsafe {
        g = *p1;
    }
    if (((g) as i32) != ((22) as i32)) { abort(); };
    unsafe {
        a1[1] = 23;
        g = a1[1];
    }
    if (((g) as i32) != ((23) as i32)) { abort(); };
    unsafe {
        g = a2[1];
    }
    if (((g) as i32) != ((25) as i32)) { abort(); };
    unsafe {
        x1 = 1;
        x2 = 2;
        x3 = 3;
        x6 = 6;
    }
    unsafe {
        g = x1;
    }
    if (((g) as i32) != ((1) as i32)) { abort(); };
    unsafe {
        g = x2;
    }
    if (((g) as i32) != ((2) as i32)) { abort(); };
    unsafe {
        g = x3;
    }
    if (((g) as i32) != ((3) as i32)) { abort(); };
    unsafe {
        g = x4;
    }
    if (((g) as i32) != ((4) as i32)) { abort(); };
    unsafe {
        g = x5;
    }
    if (((g) as i32) != ((5) as i32)) { abort(); };
    unsafe {
        g = x6;
    }
    if (((g) as i32) != ((6) as i32)) { abort(); };
    unsafe { if (cs.strcmp(((&s1[0]) as ptr const c_char), ("abcd")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((s2), ("ABCD")) != 0 as c_int) { abort(); } };
    unsafe {
        gl = l1;
    }
    if (((gl) as c_long) != ((8) as c_long)) { abort(); };
    unsafe {
        gl = (*intp) as c_long;
    }
    if (((gl) as c_long) != ((9) as c_long)) { abort(); };
}
