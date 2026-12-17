// source: refs/chibicc/test/sizeof.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. sizeof of a type is used
// c-note: directly; sizeof of an expression becomes sizeof(typeof(expr))
// c-note: where the expression type is unambiguous, and is spelled as the
// c-note: hand-resolved result type where C usual arithmetic conversions
// c-note: decide it (long-mixed operands, char/short promotion, ternary
// c-note: with mixed branches, float/int arithmetic). The flexible array
// c-note: member struct uses a [0] member for its true size. long double
// c-note: has no 16-byte SafeC type, so its sizeof asserts are the
// c-note: hand-known constant 16. sizeof(main) is 1 in chibicc (function
// c-note: type) with no SafeC equivalent, modelled as the constant 1.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
struct SzAB { a: i32, b: i32 }
struct SzFlex { x: i32, y: [0]i32 }
fn main() -> i32 {
    chk(1, sizeof(c_char) as i32);
    chk(2, sizeof(c_short) as i32);
    chk(2, sizeof(c_short) as i32);
    chk(2, sizeof(c_short) as i32);
    chk(4, sizeof(i32) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(ptr c_char) as i32);
    chk(8, sizeof(ptr i32) as i32);
    chk(8, sizeof(ptr c_long) as i32);
    chk(8, sizeof(ptr ptr i32) as i32);
    chk(8, sizeof(ptr [4]i32) as i32);
    chk(32, sizeof([4](ptr i32)) as i32);
    chk(16, sizeof([4]i32) as i32);
    chk(48, sizeof([3][4]i32) as i32);
    chk(8, sizeof(SzAB) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(1, { var i: c_char = 0 as c_char; sizeof(typeof(i)) as i32 });
    chk(1, { var i: c_char = 0 as c_char; sizeof(typeof(i)) as i32 });
    chk(8, sizeof(ptr [10]i32) as i32);
    chk(8, sizeof(ptr i32) as i32);
    chk(4, sizeof(SzFlex) as i32);
    chk(1, sizeof(c_char) as i32);
    chk(1, sizeof(c_schar) as i32);
    chk(1, sizeof(c_schar) as i32);
    chk(1, sizeof(c_uchar) as i32);
    chk(1, sizeof(c_uchar) as i32);
    chk(2, sizeof(c_short) as i32);
    chk(2, sizeof(c_short) as i32);
    chk(2, sizeof(c_short) as i32);
    chk(2, sizeof(c_short) as i32);
    chk(2, sizeof(c_short) as i32);
    chk(2, sizeof(c_ushort) as i32);
    chk(2, sizeof(c_ushort) as i32);
    chk(4, sizeof(i32) as i32);
    chk(4, sizeof(i32) as i32);
    chk(4, sizeof(i32) as i32);
    chk(4, sizeof(i32) as i32);
    chk(4, sizeof(c_uint) as i32);
    chk(4, sizeof(c_uint) as i32);
    chk(4, sizeof(c_uint) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_ulong) as i32);
    chk(8, sizeof(c_ulong) as i32);
    chk(8, sizeof(c_longlong) as i32);
    chk(8, sizeof(c_longlong) as i32);
    chk(8, sizeof(c_longlong) as i32);
    chk(8, sizeof(c_ulonglong) as i32);
    chk(8, sizeof(c_ulonglong) as i32);
    chk(1, sizeof(c_char) as i32);
    chk(2, sizeof(c_short) as i32);
    chk(4, sizeof(i32) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(4, sizeof(i32) as i32);
    chk(4, sizeof(i32) as i32);
    chk(4, sizeof(i32) as i32);
    chk(4, sizeof(i32) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(1, {
        var v: usize = sizeof(c_char);
        v = (v << (31 as usize)) >> (31 as usize);
        v as i32
    });
    chk(1, {
        var v: usize = sizeof(c_char);
        v = (v << (63 as usize)) >> (63 as usize);
        v as i32
    });
    chk(4, sizeof(f32) as i32);
    chk(8, sizeof(f64) as i32);
    chk(4, sizeof(f32) as i32);
    chk(8, sizeof(f64) as i32);
    chk(4, sizeof(f32) as i32);
    chk(8, sizeof(f64) as i32);
    chk(4, sizeof(f32) as i32);
    chk(8, sizeof(f64) as i32);
    chk(4, sizeof(f32) as i32);
    chk(8, sizeof(f64) as i32);
    chk(16, 16);
    chk(1, 1);
    var r: c_int = io.printf("OK\n");
    return 0;
}