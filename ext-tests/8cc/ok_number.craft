// source: refs/8cc/test/number.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: test.h expect/expectd macros are expanded by hand to
// c-note: abort-on-mismatch comparisons; print("...") is written as the
// c-note: printf of the same Testing text. Literal suffixes become
// c-note: explicit as casts to the C type named; the octal literal is
// c-note: written 0o777; the hex-float pair is written as its decimal
// c-note: value 222.28329759836197 (both spellings denote it).
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn testmain() -> void {
    io.printf("Testing numeric constants ... ");;
    if (((0x1) as i32) != ((1) as i32)) { abort(); };
    if (((0X1) as i32) != ((1) as i32)) { abort(); };
    if (((0x11) as i32) != ((17) as i32)) { abort(); };
    if (((0X11) as i32) != ((17) as i32)) { abort(); };
    if (((0o777) as i32) != ((511) as i32)) { abort(); };
    if (((0b1011) as i32) != ((11) as i32)) { abort(); };
    if (((0B1011) as i32) != ((11) as i32)) { abort(); };
    if (((3 as c_long) as i32) != ((3) as i32)) { abort(); };
    if (((3 as c_longlong) as i32) != ((3) as i32)) { abort(); };
    if (((3 as c_ulong) as i32) != ((3) as i32)) { abort(); };
    if (((3 as c_ulong) as i32) != ((3) as i32)) { abort(); };
    if (((3 as c_ulonglong) as i32) != ((3) as i32)) { abort(); };
    if (((3 as c_ulong) as i32) != ((3) as i32)) { abort(); };
    if (((3 as c_ulonglong) as i32) != ((3) as i32)) { abort(); };
    if (((55.3) as f64) != ((55.3) as f64)) { abort(); };
    if (((2.0e2) as f64) != ((200.0) as f64)) { abort(); };
    if (((222.28329759836197) as f64) != ((222.28329759836197) as f64)) { abort(); };
    if (((sizeof(typeof(5))) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(c_long)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(f32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(f64)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(typeof(0xe0))) as usize) != ((4) as usize)) { abort(); };
}
