// source: refs/chibicc/test/alignof.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. _Alignas(N) members become
// c-note: wrapper structs with pragma(align(N)) holding one field, in arrays
// c-note: or as member types, so field offsets keep the _Alignas spacing.
// c-note: pointer differences are usize differences inside unsafe (TI-10).
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i64, a: i64) -> void {
    if (a != e) {
        libc.abort();
    }
}
struct Char2 { a: c_char, b: c_char }
struct CharLong { a: c_char, b: c_long }
pragma(align(8))
struct Al8 { c: c_char }
pragma(align(16))
struct Al16 { c: c_char }
pragma(align(32))
struct Al32 { c: c_char }
pragma(align(512))
struct Al512 { v: i32 }
struct Outer16 { x: Al16, y: Al16 }
struct T8 { a: Al8 }
var g1: Al512 = Al512 { v: 0 };
var g2: Al512 = Al512 { v: 0 };
var g3: c_char = 0 as c_char;
var g4: i32 = 0;
var g5: c_long = 0 as c_long;
var g6: c_char = 0 as c_char;
fn main() -> i32 {
    chk(1, alignof(c_char) as i64);
    chk(2, alignof(c_short) as i64);
    chk(4, alignof(i32) as i64);
    chk(8, alignof(c_long) as i64);
    chk(8, alignof(c_longlong) as i64);
    chk(1, alignof([3]c_char) as i64);
    chk(4, alignof([3]i32) as i64);
    chk(1, alignof([2]Char2) as i64);
    chk(8, alignof([2]CharLong) as i64);
    chk(1, {
        var x: c_char = 0 as c_char;
        var y: c_char = 0 as c_char;
        var d: i64 = 0;
        unsafe {
            d = (((&y) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i64;
        }
        d
    });
    chk(8, {
        var a: [2]Al8 = [Al8 { c: 0 as c_char }, Al8 { c: 0 as c_char }];
        var d: i64 = 0;
        unsafe {
            d = (((&a[1].c) as ptr c_char) as usize - ((&a[0].c) as ptr c_char) as usize) as i64;
        }
        d
    });
    chk(32, {
        var a: [2]Al32 = [Al32 { c: 0 as c_char }, Al32 { c: 0 as c_char }];
        var d: i64 = 0;
        unsafe {
            d = (((&a[1].c) as ptr c_char) as usize - ((&a[0].c) as ptr c_char) as usize) as i64;
        }
        d
    });
    chk(32, {
        var a: [2]Al32 = [Al32 { c: 0 as c_char }, Al32 { c: 0 as c_char }];
        var d: i64 = 0;
        unsafe {
            d = (((&a[1]) as ptr c_char) as usize - ((&a[0]) as ptr c_char) as usize) as i64;
        }
        d
    });
    chk(16, {
        var a: Outer16 = Outer16 { x: Al16 { c: 0 as c_char }, y: Al16 { c: 0 as c_char } };
        var d: i64 = 0;
        unsafe {
            d = (((&a.y.c) as ptr c_char) as usize - ((&a.x.c) as ptr c_char) as usize) as i64;
        }
        d
    });
    chk(8, alignof(T8) as i64);
    chk(0, {
        var d: i64 = 0;
        unsafe {
            d = (((( &g1) as ptr Al512) as usize) % (512 as usize)) as i64;
        }
        d
    });
    chk(0, {
        var d: i64 = 0;
        unsafe {
            d = (((( &g2) as ptr Al512) as usize) % (512 as usize)) as i64;
        }
        d
    });
    chk(0, {
        var d: i64 = 0;
        unsafe {
            d = (((( &g4) as ptr i32) as usize) % (4 as usize)) as i64;
        }
        d
    });
    chk(0, {
        var d: i64 = 0;
        unsafe {
            d = (((( &g5) as ptr c_long) as usize) % (8 as usize)) as i64;
        }
        d
    });
    chk(1, alignof(c_char) as i64);
    chk(4, alignof(i32) as i64);
    chk(1, { var x: c_char = 0 as c_char; alignof(typeof(x)) as i64 });
    chk(4, { var x: i32 = 0; alignof(typeof(x)) as i64 });
    chk(1, ((alignof(c_char) << (31 as usize)) >> (31 as usize)) as i64);
    chk(1, {
        var v: usize = alignof(c_char);
        v = (v << (63 as usize)) >> (63 as usize);
        v as i64
    });
    chk(1, {
        var x: c_char = 0 as c_char;
        ((alignof(typeof(x)) << (63 as usize)) >> (63 as usize)) as i64
    });
    chk(0, {
        var x: [16]c_char = [0, ..];
        var d: i64 = 0;
        unsafe {
            d = (((( &x[0]) as ptr c_char) as usize) % (16 as usize)) as i64;
        }
        d
    });
    chk(0, {
        var x: [17]c_char = [0, ..];
        var d: i64 = 0;
        unsafe {
            d = (((( &x[0]) as ptr c_char) as usize) % (16 as usize)) as i64;
        }
        d
    });
    chk(0, {
        var x: [100]c_char = [0, ..];
        var d: i64 = 0;
        unsafe {
            d = (((( &x[0]) as ptr c_char) as usize) % (16 as usize)) as i64;
        }
        d
    });
    chk(0, {
        var x: [101]c_char = [0, ..];
        var d: i64 = 0;
        unsafe {
            d = (((( &x[0]) as ptr c_char) as usize) % (16 as usize)) as i64;
        }
        d
    });
    var r: c_int = io.printf("OK\n");
    return 0;
}