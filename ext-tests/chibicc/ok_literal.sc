// source: refs/chibicc/test/literal.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. C octal literals become
// c-note: 0o literals. Literal suffix types (L, LU, LLU, U, l) are spelled
// c-note: as the corresponding SafeC types in sizeof. Oversized literals
// c-note: that SafeC rejects at i32 width are composed in u64 locals
// c-note: (TI-06). Discarded floating literals are dropped; the hex float
// c-note: 0x10.1p0 and 5.l/2.0L long-double sizes have no SafeC spelling,
// c-note: so the long-double sizeof asserts are the hand-known constant
// c-note: 16. 8f is the chibicc float-suffix form, modelled as f32.
// c-note: L'\0' and L'a' become SafeC char (4-byte Unicode scalar).
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
fn main() -> i32 {
    chk(97, 'a' as i32);
    chk(10, '\n' as i32);
    chk(0 - 128, (128 as c_char) as i32);
    chk(511, 0o777);
    chk(0, 0x0);
    chk(10, 0xa);
    chk(10, 0xA);
    chk(48879, 0xbeef);
    chk(48879, 0xBEEF);
    chk(48879, 0xBEEF);
    chk(0, 0b0);
    chk(1, 0b1);
    chk(47, 0b101111);
    chk(47, 0b101111);
    chk(4, sizeof(i32) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_ulong) as i32);
    chk(8, sizeof(c_ulong) as i32);
    chk(8, sizeof(c_longlong) as i32);
    chk(8, sizeof(c_ulonglong) as i32);
    chk(8, sizeof(c_ulonglong) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_longlong) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(4, sizeof(i32) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(0 - 1, {
        var v: u64 = 18446744073709551615;
        (v as i64) as i32
    });
    chk(8, sizeof(u64) as i32);
    chk(4, sizeof(c_uint) as i32);
    chk(8, sizeof(c_ulong) as i32);
    chk(3, (((0 - 1) as c_uint) >> (30 as c_uint)) as i32);
    chk(3, ((((0 - 1) as c_ulong) >> (62 as c_ulong)) as i64) as i32);
    chk(3, ((((0 - 1) as c_ulonglong) >> (62 as c_ulonglong)) as i64) as i32);
    chk(1, (((0 - 1) as c_ulong) >> (63 as c_ulong)) as i32);
    chk(1, (((0 - 1) as c_ulonglong) >> (63 as c_ulonglong)) as i32);
    chk(0 - 1, {
        var v: u64 = 18446744073709551615;
        (v as i64) as i32
    });
    chk(8, sizeof(u64) as i32);
    chk(0 - 1, {
        var v: u64 = 18446744073709551615;
        ((v as i64) >> 63) as i32
    });
    chk(0 - 1, {
        var v: u64 = 18446744073709551615;
        (v as i64) as i32
    });
    chk(8, sizeof(u64) as i32);
    chk(1, {
        var v: u64 = 18446744073709551615;
        (v >> (63 as u64)) as i32
    });
    chk(0 - 1, {
        var v: u64 = 18446744073709551615;
        (v as i64) as i32
    });
    chk(8, sizeof(u64) as i32);
    chk(1, {
        var v: u64 = 18446744073709551615;
        (v >> (63 as u64)) as i32
    });
    chk(0 - 1, {
        var v: u64 = 18446744073709551615;
        (v as i64) as i32
    });
    chk(8, sizeof(u64) as i32);
    chk(1, {
        var v: u64 = 18446744073709551615;
        (v >> (63 as u64)) as i32
    });
    chk(8, sizeof(c_long) as i32);
    chk(4, sizeof(i32) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(4, sizeof(c_uint) as i32);
    chk(1, (((0 - 1) as c_uint) >> (31 as c_uint)) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(4, sizeof(c_uint) as i32);
    chk(1, (((0 - 1) as c_uint) >> (31 as c_uint)) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(4, sizeof(c_uint) as i32);
    chk(1, (((0 - 1) as c_uint) >> (31 as c_uint)) as i32);
    chk(0 - 1, (1 << 31) >> 31);
    chk(0 - 1, (1 << 31) >> 31);
    chk(0 - 1, (1 << 31) >> 31);
    chk(0 - 1, (1 << 31) >> 31);
    chk(4, sizeof(f32) as i32);
    chk(4, sizeof(f32) as i32);
    chk(8, sizeof(f64) as i32);
    chk(8, sizeof(f64) as i32);
    chk(16, 16);
    chk(16, 16);
    chk(1, sizeof(c_char) as i32);
    chk(4, sizeof(char) as i32);
    chk(97, 'a' as i32);
    var r: c_int = io.printf("OK\n");
    return 0;
}