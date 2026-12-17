// source: refs/8cc/test/float.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect/expectf/expectd/expect_string macros are
// c-note: expanded by hand to abort-on-mismatch comparisons;
// c-note: print("...") is written as the printf of the same Testing
// c-note: text. <float.h> constants are written as values (powers of
// c-note: two by division or via the f32_bits/f64_bits helpers, which
// c-note: bit-cast integer bit patterns inside unsafe, replacing the
// c-note: *(float*)&(uint32_t){1} compound literals). fmt's va_list
// c-note: forwarding to vsnprintf is concretised: fmtint/fmtdbl call
// c-note: sprintf with %d/%a directly into a file-scope buffer var.
// c-note: long double maps to f64, so the __8cc__ LDBL checks use the
// c-note: double values. The expect(0.7, .7) line truncates both
// c-note: sides to int, as the int,int helper signature does in C.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
var fmt_buf: [128]c_char = [0 as c_char, ..];
fn f32_bits(u: u32) -> f32 {
    var r: f32 = 0.0 as f32;
    unsafe {
        r = *((&u) as ptr f32);
    }
    return r;
}
fn f64_bits(hi: u64, lo: u64) -> f64 {
    var scale: u64 = 4294967296;
    var u: u64 = hi * scale + lo;
    var r: f64 = 0.0;
    unsafe {
        r = *((&u) as ptr f64);
    }
    return r;
}
fn tf1(a: f32) -> f32 {
    return a;
}
fn tf2(a: f64) -> f32 {
    return a as f32;
}
fn tf3(a: i32) -> f32 {
    return a as f32;
}
fn td1(a: f32) -> f64 {
    return a as f64;
}
fn td2(a: f64) -> f64 {
    return a;
}
fn td3(a: i32) -> f64 {
    return a as f64;
}
fn recursive(a: f64) -> f64 {
    if a < 10.0 {
        return a;
    }
    return recursive(3.33);
}
fn fmtint(x: i32) -> ptr c_char {
    unsafe {
        io.sprintf((&fmt_buf[0]) as ptr c_char, "%d", x as c_int);
        return (&fmt_buf[0]) as ptr c_char;
    }
}
fn fmtdbl(x: f64) -> ptr c_char {
    unsafe {
        io.sprintf((&fmt_buf[0]) as ptr c_char, "%a", x);
        return (&fmt_buf[0]) as ptr c_char;
    }
}
fn std() -> void {
    unsafe { if (cs.strcmp((fmtint(21)), ("21")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(0)), ("0")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(2)), ("2")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(1)), ("1")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(6)), ("6")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtdbl(1.0 / 8388608.0)), ("0x1p-23")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(24)), ("24")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtdbl((f32_bits(2139095039) as f64))), ("0x1.fffffep+127")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(38)), ("38")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(128)), ("128")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtdbl((f32_bits(8388608) as f64))), ("0x1p-126")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(0 - 37)), ("-37")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(0 - 125)), ("-125")) != 0 as c_int) { abort(); } };
    if ((((f32_bits(1) as f64)) as f64) != (((f32_bits(1) as f64)) as f64)) { abort(); };
    unsafe { if (cs.strcmp((fmtdbl((f32_bits(1) as f64))), ("0x1p-149")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(15)), ("15")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtdbl(1.0 / 4503599627370496.0)), ("0x1p-52")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(53)), ("53")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtdbl(f64_bits(2251799813685247, 4294967295))), ("0x1.fffffffffffffp+1023")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(308)), ("308")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(1024)), ("1024")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtdbl(f64_bits(1048576, 0))), ("0x1p-1022")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(0 - 307)), ("-307")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(0 - 1021)), ("-1021")) != 0 as c_int) { abort(); } };
    if (((f64_bits(0, 1)) as f64) != ((f64_bits(0, 1)) as f64)) { abort(); };
    unsafe { if (cs.strcmp((fmtdbl(f64_bits(0, 1))), ("0x0.0000000000001p-1022")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(15)), ("15")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtdbl(1.0 / 4503599627370496.0)), ("0x1p-52")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(53)), ("53")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtdbl(f64_bits(2251799813685247, 4294967295))), ("0x1.fffffffffffffp+1023")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(308)), ("308")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(1024)), ("1024")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtdbl(f64_bits(1048576, 0))), ("0x1p-1022")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(0 - 307)), ("-307")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((fmtint(0 - 1021)), ("-1021")) != 0 as c_int) { abort(); } };
    if (((f64_bits(0, 1)) as f64) != ((f64_bits(0, 1)) as f64)) { abort(); };
    unsafe { if (cs.strcmp((fmtdbl(f64_bits(0, 1))), ("0x0.0000000000001p-1022")) != 0 as c_int) { abort(); } };
}
fn testmain() -> void {
    io.printf("Testing float ... ");;
    std();
    if (((0) as i32) != ((0) as i32)) { abort(); };
    var v1: f32 = 10.0 as f32;
    var v2: f32 = v1;
    if (((v1) as f32) != ((10.0) as f32)) { abort(); };
    if (((v2) as f32) != ((10.0) as f32)) { abort(); };
    return;
    var v3: f64 = 20.0;
    var v4: f64 = v3;
    if (((v3) as f64) != ((20.0) as f64)) { abort(); };
    if (((v4) as f64) != ((20.0) as f64)) { abort(); };
    if (((1.0) as f32) != ((1.0) as f32)) { abort(); };
    if (((1.0 + 0.5) as f32) != ((1.5) as f32)) { abort(); };
    if (((1.0 - 0.5) as f32) != ((0.5) as f32)) { abort(); };
    if (((1.0 * 2.0) as f32) != ((2.0) as f32)) { abort(); };
    if (((1.0 / 4.0) as f32) != ((0.25) as f32)) { abort(); };
    if (((1.0 + 2.0) as f32) != ((3.0) as f32)) { abort(); };
    if (((5.0 - 2.5) as f32) != ((2.5) as f32)) { abort(); };
    if (((1.0 * 2.0) as f32) != ((2.0) as f32)) { abort(); };
    if (((1.0 / 4.0) as f32) != ((0.25) as f32)) { abort(); };
    if (((tf1(10.5 as f32)) as f32) != ((10.5) as f32)) { abort(); };
    if (((tf1(10 as f32)) as f32) != ((10.0) as f32)) { abort(); };
    if (((tf2(10.6)) as f32) != ((10.6) as f32)) { abort(); };
    if (((tf2(10.0)) as f32) != ((10.0) as f32)) { abort(); };
    if (((tf3(10.7 as i32)) as f32) != ((10.0) as f32)) { abort(); };
    if (((tf3(10)) as f32) != ((10.0) as f32)) { abort(); };
    if (((td1(1.0 as f32) as f64) as f64) != ((1.0) as f64)) { abort(); };
    if (((td1(10 as f32) as f64) as f64) != ((10.0) as f64)) { abort(); };
    if (((td2(2.0)) as f64) != ((2.0) as f64)) { abort(); };
    if (((td2(10.0)) as f64) != ((10.0) as f64)) { abort(); };
    if (((td3(11.5 as i32)) as f64) != ((11.0) as f64)) { abort(); };
    if (((td3(10)) as f64) != ((10.0) as f64)) { abort(); };
    if (((recursive(100.0)) as f64) != ((3.33) as f64)) { abort(); };
}
