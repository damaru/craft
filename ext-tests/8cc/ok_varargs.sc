// source: refs/8cc/test/varargs.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: test.h expect/expectf/expectd/expect_string macros are
// c-note: expanded by hand to abort-on-mismatch comparisons;
// c-note: print("...") is written as the printf of the same Testing
// c-note: text. There are no variadic SafeC functions or va_list, so
// c-note: test_int/test_float/test_mix are concretised to named
// c-note: parameters holding exactly the arguments their sole calls
// c-note: pass, in va_arg order. test_builtin's __builtin_reg_class
// c-note: checks (an __8cc__-only branch) are dropped. fmt's va_list
// c-note: forwarding to vsprintf is concretised to direct sprintf
// c-note: calls into the same static-shaped buffer (a file-scope var).
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
const sabc: str = "abc";
const sd: str = "d";
var va_buf: [100]c_char = [0 as c_char, ..];
fn test_builtin() -> void {
}
fn test_int(a: i32, b: i32, c: i32, d: i32, e: i32) -> void {
    if (((a) as i32) != ((1) as i32)) { abort(); };
    if (((b) as i32) != ((2) as i32)) { abort(); };
    if (((c) as i32) != ((3) as i32)) { abort(); };
    if (((d) as i32) != ((5) as i32)) { abort(); };
    if (((e) as i32) != ((8) as i32)) { abort(); };
}
fn test_float(a: f32, b: f64, c: f64, d: f64) -> void {
    if (((a) as f32) != ((1.0) as f32)) { abort(); };
    if (((b) as f64) != ((2.0) as f64)) { abort(); };
    if (((c) as f64) != ((4.0) as f64)) { abort(); };
    if (((d) as f64) != ((8.0) as f64)) { abort(); };
}
fn test_mix(p: ptr const c_char, dv: f64, iv: i32, sv: ptr const c_char, iv2: i32) -> void {
    unsafe { if (cs.strcmp((p), ("abc")) != 0 as c_int) { abort(); } };
    if (((dv) as f64) != ((2.0) as f64)) { abort(); };
    if (((iv) as i32) != ((4) as i32)) { abort(); };
    unsafe { if (cs.strcmp((sv), ("d")) != 0 as c_int) { abort(); } };
    if (((iv2) as i32) != ((5) as i32)) { abort(); };
}
fn test_va_list() -> void {
    unsafe {
        io.sprintf((&va_buf[0]) as ptr c_char, "");
    }
    unsafe { if (cs.strcmp(((&va_buf[0]) as ptr const c_char), ("")) != 0 as c_int) { abort(); } };
    unsafe {
        io.sprintf((&va_buf[0]) as ptr c_char, "%d", 3 as c_int);
    }
    unsafe { if (cs.strcmp(((&va_buf[0]) as ptr const c_char), ("3")) != 0 as c_int) { abort(); } };
    unsafe {
        io.sprintf((&va_buf[0]) as ptr c_char, "%d,%.1f,%d,%.1f,%s", 3 as c_int, 1.0, 6 as c_int, 2.0, "abc");
    }
    unsafe { if (cs.strcmp(((&va_buf[0]) as ptr const c_char), ("3,1.0,6,2.0,abc")) != 0 as c_int) { abort(); } };
}
fn testmain() -> void {
    io.printf("Testing varargs ... ");;
    test_builtin();
    test_int(1, 2, 3, 5, 8);
    test_float(1.0 as f32, 2.0, 4.0, 8.0);
    unsafe {
        test_mix(raw_ptr(sabc) as ptr const c_char, 2.0, 4, raw_ptr(sd) as ptr const c_char, 5);
    }
    test_va_list();
}
