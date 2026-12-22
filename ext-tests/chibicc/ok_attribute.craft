// source: refs/chibicc/test/attribute.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. GNU __attribute__((packed))
// c-note: becomes pragma(packed) and __attribute__((aligned(N))) becomes
// c-note: pragma(align(N)) on file-scope structs; the repeated local struct
// c-note: spellings and typedef forms collapse to these named types.
// c-note: offsetof is a usize address difference inside unsafe (TI-10).
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i64, a: i64) -> void {
    if (a != e) {
        libc.abort();
    }
}
pragma(packed)
struct PkAB { a: c_char, b: i32 }
pragma(packed)
struct PkAB2 { a: c_char, b: [2]i32 }
pragma(align(8))
struct Al8I { a: i32 }
pragma(align(8))
struct Al8AB { a: c_char, b: i32 }
pragma(align(8))
pragma(packed)
struct Al8PkAB { a: c_char, b: i32 }
pragma(align(16))
struct Al16AB { a: c_char, b: i32 }
fn main() -> i32 {
    chk(5, sizeof(PkAB) as i64);
    chk(0, {
        var x: PkAB = PkAB { a: 0 as c_char, b: 0 };
        var d: i64 = 0;
        unsafe { d = (((&x.a) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i64; }
        d
    });
    chk(1, {
        var x: PkAB = PkAB { a: 0 as c_char, b: 0 };
        var d: i64 = 0;
        unsafe { d = (((&x.b) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i64; }
        d
    });
    chk(9, sizeof(PkAB2) as i64);
    chk(9, sizeof(PkAB2) as i64);
    chk(1, {
        var x: PkAB2 = PkAB2 { a: 0 as c_char, b: [0, 0] };
        var d: i64 = 0;
        unsafe { d = (((&x.b) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i64; }
        d
    });
    chk(1, alignof(PkAB2) as i64);
    chk(8, alignof(Al8I) as i64);
    chk(8, alignof(Al8I) as i64);
    chk(8, alignof(Al8AB) as i64);
    chk(8, alignof(Al8PkAB) as i64);
    chk(8, alignof(Al8PkAB) as i64);
    chk(1, {
        var x: Al8PkAB = Al8PkAB { a: 0 as c_char, b: 0 };
        var d: i64 = 0;
        unsafe { d = (((&x.b) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i64; }
        d
    });
    chk(1, {
        var x: Al8PkAB = Al8PkAB { a: 0 as c_char, b: 0 };
        var d: i64 = 0;
        unsafe { d = (((&x.b) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i64; }
        d
    });
    chk(8, alignof(Al8PkAB) as i64);
    chk(8, alignof(Al8PkAB) as i64);
    chk(1, {
        var x: Al8PkAB = Al8PkAB { a: 0 as c_char, b: 0 };
        var d: i64 = 0;
        unsafe { d = (((&x.b) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i64; }
        d
    });
    chk(8, alignof(Al8AB) as i64);
    chk(1, {
        var x: Al8AB = Al8AB { a: 0 as c_char, b: 0 };
        var d: i64 = 0;
        unsafe { d = (((&x.b) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i64; }
        d
    });
    chk(16, alignof(Al16AB) as i64);
    chk(0, {
        var x: PkAB = PkAB { a: 0 as c_char, b: 0 };
        var d: i64 = 0;
        unsafe { d = (((&x.a) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i64; }
        d
    });
    chk(1, {
        var x: PkAB = PkAB { a: 0 as c_char, b: 0 };
        var d: i64 = 0;
        unsafe { d = (((&x.b) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i64; }
        d
    });
    chk(1, {
        var x: Al8PkAB = Al8PkAB { a: 0 as c_char, b: 0 };
        var d: i64 = 0;
        unsafe { d = (((&x.b) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i64; }
        d
    });
    var r: c_int = io.printf("OK\n");
    return 0;
}