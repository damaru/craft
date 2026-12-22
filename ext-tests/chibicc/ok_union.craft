// source: refs/chibicc/test/union.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. Local unions become
// c-note: file-scope unions. Anonymous struct/union members are flattened
// c-note: into the enclosing type (their fields keep the same offsets).
// c-note: Every union field access is inside unsafe.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
union U6 { a: i32, b: [6]c_char }
union U4 { a: i32, b: [4]c_char }
union UAB { a: i32, b: i32 }
struct UABs { a: i32, b: i32 }
union UNest { c: UABs }
union UBytes { a: c_uchar, b: c_uchar, c: c_uchar, d: c_uchar, e: c_long }
struct FlatOuter { a: i32, b: i32, c: i32, d: i32 }
fn main() -> i32 {
    chk(8, sizeof(U6) as i32);
    chk(3, {
        var x: U4 = U4 { a: 0 };
        var t: i32 = 0;
        unsafe { x.a = 515; t = x.b[0] as i32; }
        t
    });
    chk(2, {
        var x: U4 = U4 { a: 0 };
        var t: i32 = 0;
        unsafe { x.a = 515; t = x.b[1] as i32; }
        t
    });
    chk(0, {
        var x: U4 = U4 { a: 0 };
        var t: i32 = 0;
        unsafe { x.a = 515; t = x.b[2] as i32; }
        t
    });
    chk(0, {
        var x: U4 = U4 { a: 0 };
        var t: i32 = 0;
        unsafe { x.a = 515; t = x.b[3] as i32; }
        t
    });
    chk(3, {
        var x: UAB = UAB { a: 0 };
        var y: UAB = UAB { a: 0 };
        unsafe { x.a = 3; y.a = 5; }
        y = x;
        var t: i32 = 0;
        unsafe { t = y.a; }
        t
    });
    chk(3, {
        var x: UNest = UNest { c: UABs { a: 0, b: 0 } };
        var y: UNest = UNest { c: UABs { a: 0, b: 0 } };
        unsafe { x.c.b = 3; y.c.b = 5; }
        y = x;
        var t: i32 = 0;
        unsafe { t = y.c.b; }
        t
    });
    chk(239, {
        var x: UBytes = UBytes { e: 0 as c_long };
        var t: i32 = 0;
        unsafe { var dead: u64 = 3735928559; x.e = dead as c_long; t = x.a as i32; }
        t
    });
    chk(190, {
        var x: UBytes = UBytes { e: 0 as c_long };
        var t: i32 = 0;
        unsafe { var dead: u64 = 3735928559; x.e = dead as c_long; t = x.b as i32; }
        t
    });
    chk(173, {
        var x: UBytes = UBytes { e: 0 as c_long };
        var t: i32 = 0;
        unsafe { var dead: u64 = 3735928559; x.e = dead as c_long; t = x.c as i32; }
        t
    });
    chk(222, {
        var x: UBytes = UBytes { e: 0 as c_long };
        var t: i32 = 0;
        unsafe { var dead: u64 = 3735928559; x.e = dead as c_long; t = x.d as i32; }
        t
    });
    chk(3, { var x: FlatOuter = FlatOuter { a: 0, b: 0, c: 0, d: 0 }; x.a = 3; x.b });
    chk(5, { var x: FlatOuter = FlatOuter { a: 0, b: 0, c: 0, d: 0 }; x.d = 5; x.c });
    var r: c_int = io.printf("OK\n");
    return 0;
}