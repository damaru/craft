// source: refs/chibicc/test/struct.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. Local struct definitions
// c-note: become file-scope named structs; the inner shadowing struct t
// c-note: in the scope test is dropped and the outer size-2 struct is
// c-note: used. Forward struct pointers become pointers to the named
// c-note: file-scope struct. Arrow accesses become (*p).field inside
// c-note: unsafe, sequenced through temps. SafeC empty-struct size is 1
// c-note: (spec Q68) where C is 0; that assert is kept form-for-form.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
struct StAB { a: i32, b: i32 }
struct StCIC { a: c_char, b: i32, c: c_char }
struct StCC { a: c_char, b: c_char }
struct StArr { a: [3]c_char, b: [5]c_char }
struct StB1 { b: c_char }
struct StNest { a: StB1 }
struct StAonly { a: i32 }
struct StA3 { a: [3]i32 }
struct StT2 { a: [2]c_char }
struct StTa { a: c_char }
struct StX { x: i32 }
struct StEmpty { }
struct StCLong { a: c_char, b: c_long }
struct StCShort { a: c_char, b: c_short }
struct FooS { x: i32 }
struct TSNext { next: ptr TSNext, x: i32 }
fn main() -> i32 {
    chk(1, { var x: StAB = StAB { a: 0, b: 0 }; x.a = 1; x.b = 2; x.a });
    chk(2, { var x: StAB = StAB { a: 0, b: 0 }; x.a = 1; x.b = 2; x.b });
    chk(1, { var x: StCIC = StCIC { a: 0 as c_char, b: 0, c: 0 as c_char }; x.a = 1 as c_char; x.b = 2; x.c = 3 as c_char; x.a as i32 });
    chk(2, { var x: StCIC = StCIC { a: 0 as c_char, b: 0, c: 0 as c_char }; x.a = 1 as c_char; x.b = 1; x.b = 2; x.c = 3 as c_char; x.b });
    chk(3, { var x: StCIC = StCIC { a: 0 as c_char, b: 0, c: 0 as c_char }; x.a = 1 as c_char; x.b = 2; x.c = 3 as c_char; x.c as i32 });
    chk(0, {
        var x: [3]StCC = [StCC { a: 0 as c_char, b: 0 as c_char }, StCC { a: 0 as c_char, b: 0 as c_char }, StCC { a: 0 as c_char, b: 0 as c_char }];
        var p: ptr c_char = (&x[0].a) as ptr c_char;
        unsafe { p[0] = 0 as c_char; }
        x[0].a as i32
    });
    chk(1, {
        var x: [3]StCC = [StCC { a: 0 as c_char, b: 0 as c_char }, StCC { a: 0 as c_char, b: 0 as c_char }, StCC { a: 0 as c_char, b: 0 as c_char }];
        var p: ptr c_char = (&x[0].a) as ptr c_char;
        unsafe { p[1] = 1 as c_char; }
        x[0].b as i32
    });
    chk(2, {
        var x: [3]StCC = [StCC { a: 0 as c_char, b: 0 as c_char }, StCC { a: 0 as c_char, b: 0 as c_char }, StCC { a: 0 as c_char, b: 0 as c_char }];
        var p: ptr c_char = (&x[0].a) as ptr c_char;
        unsafe { p[2] = 2 as c_char; }
        x[1].a as i32
    });
    chk(3, {
        var x: [3]StCC = [StCC { a: 0 as c_char, b: 0 as c_char }, StCC { a: 0 as c_char, b: 0 as c_char }, StCC { a: 0 as c_char, b: 0 as c_char }];
        var p: ptr c_char = (&x[0].a) as ptr c_char;
        unsafe { p[3] = 3 as c_char; }
        x[1].b as i32
    });
    chk(6, {
        var x: StArr = StArr { a: [0, 0, 0], b: [0, 0, 0, 0, 0] };
        var p: ptr c_char = null;
        unsafe { p = ((&x) as ptr StArr) as ptr c_char; }
        x.a[0] = 6 as c_char;
        var t: i32 = 0;
        unsafe { t = p[0] as i32; }
        t
    });
    chk(7, {
        var x: StArr = StArr { a: [0, 0, 0], b: [0, 0, 0, 0, 0] };
        var p: ptr c_char = null;
        unsafe { p = ((&x) as ptr StArr) as ptr c_char; }
        x.b[0] = 7 as c_char;
        var t: i32 = 0;
        unsafe { t = p[3] as i32; }
        t
    });
    chk(6, { var x: StNest = StNest { a: StB1 { b: 0 as c_char } }; x.a.b = 6 as c_char; x.a.b as i32 });
    chk(4, { var x: StAonly = StAonly { a: 0 }; sizeof(typeof(x)) as i32 });
    chk(8, { var x: StAB = StAB { a: 0, b: 0 }; sizeof(typeof(x)) as i32 });
    chk(8, { var x: StAB = StAB { a: 0, b: 0 }; sizeof(typeof(x)) as i32 });
    chk(12, { var x: StA3 = StA3 { a: [0, 0, 0] }; sizeof(typeof(x)) as i32 });
    chk(16, { var x: [4]StAonly = [StAonly { a: 0 }, StAonly { a: 0 }, StAonly { a: 0 }, StAonly { a: 0 }]; sizeof(typeof(x)) as i32 });
    chk(24, { var x: [2]StA3 = [StA3 { a: [0, 0, 0] }, StA3 { a: [0, 0, 0] }]; sizeof(typeof(x)) as i32 });
    chk(2, { var x: StCC = StCC { a: 0 as c_char, b: 0 as c_char }; sizeof(typeof(x)) as i32 });
    chk(0, sizeof(StEmpty) as i32);
    chk(8, { var x: StCIC8 = StCIC8 { a: 0 as c_char, b: 0 }; sizeof(typeof(x)) as i32 });
    chk(8, { var x: SAB2 = SAB2 { a: 0, b: 0 as c_char }; sizeof(typeof(x)) as i32 });
    chk(8, { var x: StAB = StAB { a: 0, b: 0 }; var y: StAB = StAB { a: 0, b: 0 }; sizeof(typeof(y)) as i32 });
    chk(8, { var x: StAB = StAB { a: 0, b: 0 }; var y: StAB = StAB { a: 0, b: 0 }; sizeof(typeof(y)) as i32 });
    chk(2, { var x: StT2 = StT2 { a: [0, 0] }; var y: StT2 = StT2 { a: [0, 0] }; sizeof(typeof(y)) as i32 });
    chk(3, {
        var x: StX = StX { x: 0 };
        var tv: i32 = 1;
        var y: StX = StX { x: 0 };
        y.x = 2;
        tv + y.x
    });
    chk(3, {
        var x: StTa = StTa { a: 0 as c_char };
        var y: ptr StTa = (&x) as ptr StTa;
        x.a = 3 as c_char;
        var t: i32 = 0;
        unsafe { t = (*y).a as i32; }
        t
    });
    chk(3, {
        var x: StTa = StTa { a: 0 as c_char };
        var y: ptr StTa = (&x) as ptr StTa;
        var t: i32 = 0;
        unsafe { (*y).a = 3 as c_char; }
        x.a as i32
    });
    chk(3, { var x: StAB = StAB { a: 0, b: 0 }; var y: StAB = StAB { a: 0, b: 0 }; x.a = 3; y = x; y.a });
    chk(7, {
        var x: StAB = StAB { a: 0, b: 0 };
        var y: StAB = StAB { a: 0, b: 0 };
        x.a = 7;
        var z: ptr StAB = (&y) as ptr StAB;
        unsafe { *z = x; }
        y.a
    });
    chk(7, {
        var x: StAB = StAB { a: 0, b: 0 };
        var y: StAB = StAB { a: 0, b: 0 };
        x.a = 7;
        var p: ptr StAB = (&x) as ptr StAB;
        var q: ptr StAB = (&y) as ptr StAB;
        unsafe { *q = *p; }
        y.a
    });
    chk(5, {
        var x: StCC = StCC { a: 0 as c_char, b: 0 as c_char };
        var y: StCC = StCC { a: 0 as c_char, b: 0 as c_char };
        x.a = 5 as c_char;
        y = x;
        y.a as i32
    });
    chk(3, { var x: StAB = StAB { a: 0, b: 0 }; var y: StAB = StAB { a: 0, b: 0 }; x.a = 3; y = x; y.a });
    chk(7, {
        var x: StAB = StAB { a: 0, b: 0 };
        var y: StAB = StAB { a: 0, b: 0 };
        x.a = 7;
        var z: ptr StAB = (&y) as ptr StAB;
        unsafe { *z = x; }
        y.a
    });
    chk(7, {
        var x: StAB = StAB { a: 0, b: 0 };
        var y: StAB = StAB { a: 0, b: 0 };
        x.a = 7;
        var p: ptr StAB = (&x) as ptr StAB;
        var q: ptr StAB = (&y) as ptr StAB;
        unsafe { *q = *p; }
        y.a
    });
    chk(5, {
        var x: StCC = StCC { a: 0 as c_char, b: 0 as c_char };
        var y: StCC = StCC { a: 0 as c_char, b: 0 as c_char };
        x.a = 5 as c_char;
        y = x;
        y.a as i32
    });
    chk(8, { var x: StAB = StAB { a: 0, b: 0 }; var y: StAB = StAB { a: 0, b: 0 }; sizeof(typeof(y)) as i32 });
    chk(8, { var x: StAB = StAB { a: 0, b: 0 }; var y: StAB = StAB { a: 0, b: 0 }; sizeof(typeof(y)) as i32 });
    chk(16, { var x: StCLong = StCLong { a: 0 as c_char, b: 0 as c_long }; sizeof(typeof(x)) as i32 });
    chk(4, { var x: StCShort = StCShort { a: 0 as c_char, b: 0 as c_short }; sizeof(typeof(x)) as i32 });
    chk(8, { var bar: ptr FooS = null; sizeof(typeof(bar)) as i32 });
    chk(4, sizeof(StX) as i32);
    chk(1, {
        var a: TSNext = TSNext { next: null, x: 0 };
        var b: TSNext = TSNext { next: null, x: 0 };
        b.x = 1;
        a.next = (&b) as ptr TSNext;
        var t: i32 = 0;
        unsafe { t = (*a.next).x; }
        t
    });
    chk(4, sizeof(StX) as i32);
    chk(2, {
        var x: StAonly = StAonly { a: 1 };
        var y: StAonly = StAonly { a: 2 };
        y = x;
        y.a
    });
    chk(1, {
        var x: StAonly = StAonly { a: 1 };
        var y: StAonly = StAonly { a: 2 };
        var t: StAonly = if (1 != 0) { x } else { y };
        t.a
    });
    chk(2, {
        var x: StAonly = StAonly { a: 1 };
        var y: StAonly = StAonly { a: 2 };
        var t: StAonly = if (0 != 0) { x } else { y };
        t.a
    });
    var r: c_int = io.printf("OK\n");
    return 0;
}
struct StCIC8 { a: c_char, b: i32 }
struct SAB2 { a: i32, b: c_char }