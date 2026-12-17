// source: refs/chibicc/test/pointer.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. GNU statement expressions
// c-note: are SafeC block expressions; every dereference, index through a
// c-note: pointer and pointer arithmetic step is inside unsafe, sequenced
// c-note: through a temp where the block tail is the dereferenced value.
// c-note: Array decay is (&a[0]) as ptr T; 2[x] is rewritten x[2].
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
fn main() -> i32 {
    chk(3, {
        var x: i32 = 3;
        var t: i32 = 0;
        unsafe {
            var p: ptr i32 = (&x) as ptr i32;
            t = *p;
        }
        t
    });
    chk(3, {
        var x: i32 = 3;
        var t: i32 = 0;
        unsafe {
            var p: ptr i32 = (&x) as ptr i32;
            var pp: ptr ptr i32 = (&p) as ptr ptr i32;
            var pq: ptr ptr i32 = pp;
            t = **pq;
        }
        t
    });
    chk(5, {
        var x: i32 = 3;
        var y: i32 = 5;
        var t: i32 = 0;
        unsafe {
            var p: ptr i32 = (&x) as ptr i32;
            p = p + 1;
            t = *p;
        }
        t
    });
    chk(3, {
        var x: i32 = 3;
        var y: i32 = 5;
        var t: i32 = 0;
        unsafe {
            var p: ptr i32 = (&y) as ptr i32;
            p = p - 1;
            t = *p;
        }
        t
    });
    chk(5, {
        var x: i32 = 3;
        var y: i32 = 5;
        var t: i32 = 0;
        unsafe {
            var p: ptr i32 = (&x) as ptr i32;
            p = p - (0 - 1);
            t = *p;
        }
        t
    });
    chk(5, {
        var x: i32 = 3;
        var p: ptr i32 = (&x) as ptr i32;
        var t: i32 = 0;
        unsafe { *p = 5; t = x; }
        t
    });
    chk(7, {
        var x: i32 = 3;
        var y: i32 = 5;
        var t: i32 = 0;
        unsafe {
            var p: ptr i32 = (&x) as ptr i32;
            p = p + 1;
            *p = 7;
            t = y;
        }
        t
    });
    chk(7, {
        var x: i32 = 3;
        var y: i32 = 5;
        var t: i32 = 0;
        unsafe {
            var p: ptr i32 = (&y) as ptr i32;
            p = p - 2 + 1;
            *p = 7;
            t = x;
        }
        t
    });
    chk(5, {
        var x: i32 = 3;
        var t: i64 = 0;
        unsafe {
            var p: ptr i32 = (&x) as ptr i32;
            var q: ptr i32 = p + 2;
            t = (((q as usize) - (p as usize)) as i64) / (4 as i64) + 3;
        }
        t as i32
    });
    chk(8, { var x: i32 = 0; var y: i32 = 0; x = 3; y = 5; x + y });
    chk(8, { var x: i32 = 3; var y: i32 = 5; x + y });
    chk(3, {
        var x: [2]i32 = [0, 0];
        var p: ptr i32 = (&x[0]) as ptr i32;
        unsafe { *p = 3; }
        x[0]
    });
    chk(3, {
        var x: [3]i32 = [0, 0, 0];
        var p: ptr i32 = (&x[0]) as ptr i32;
        var t: i32 = 0;
        unsafe { *p = 3; p = p + 1; *p = 4; p = p + 1; *p = 5; var q: ptr i32 = (&x[0]) as ptr i32; t = *q; }
        t
    });
    chk(4, {
        var x: [3]i32 = [0, 0, 0];
        var p: ptr i32 = (&x[0]) as ptr i32;
        var t: i32 = 0;
        unsafe { *p = 3; p = p + 1; *p = 4; p = p + 1; *p = 5; var q: ptr i32 = (&x[0]) as ptr i32; q = q + 1; t = *q; }
        t
    });
    chk(5, {
        var x: [3]i32 = [0, 0, 0];
        var p: ptr i32 = (&x[0]) as ptr i32;
        var t: i32 = 0;
        unsafe { *p = 3; p = p + 1; *p = 4; p = p + 1; *p = 5; var q: ptr i32 = (&x[0]) as ptr i32; q = q + 2; t = *q; }
        t
    });
    chk(0, {
        var x: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        unsafe { *p = 0; }
        x[0][0]
    });
    chk(1, {
        var x: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        var t: i32 = 0;
        unsafe { p = p + 1; *p = 1; }
        x[0][1]
    });
    chk(2, {
        var x: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        unsafe { p = p + 2; *p = 2; }
        x[0][2]
    });
    chk(3, {
        var x: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        var t: i32 = 0;
        unsafe { p = p + 3; *p = 3; }
        x[1][0]
    });
    chk(4, {
        var x: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        unsafe { p = p + 4; *p = 4; }
        x[1][1]
    });
    chk(5, {
        var x: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        unsafe { p = p + 5; *p = 5; }
        x[1][2]
    });
    chk(3, {
        var x: [3]i32 = [0, 0, 0];
        var p: ptr i32 = (&x[0]) as ptr i32;
        unsafe { *p = 3; }
        x[0]
    });
    chk(4, {
        var x: [3]i32 = [0, 0, 0];
        var p: ptr i32 = (&x[0]) as ptr i32;
        unsafe { *p = 3; x[1] = 4; }
        x[1]
    });
    chk(5, {
        var x: [3]i32 = [0, 0, 0];
        var p: ptr i32 = (&x[0]) as ptr i32;
        unsafe { *p = 3; x[1] = 4; x[2] = 5; }
        x[2]
    });
    chk(5, {
        var x: [3]i32 = [0, 0, 0];
        var p: ptr i32 = (&x[0]) as ptr i32;
        unsafe { *p = 3; x[1] = 4; x[2] = 5; }
        x[2]
    });
    chk(5, {
        var x: [3]i32 = [0, 0, 0];
        var p: ptr i32 = (&x[0]) as ptr i32;
        unsafe { *p = 3; x[1] = 4; x[2] = 5; }
        x[2]
    });
    chk(0, {
        var x: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        unsafe { p[0] = 0; }
        x[0][0]
    });
    chk(1, {
        var x: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        unsafe { p[1] = 1; }
        x[0][1]
    });
    chk(2, {
        var x: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        unsafe { p[2] = 2; }
        x[0][2]
    });
    chk(3, {
        var x: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        unsafe { p[3] = 3; }
        x[1][0]
    });
    chk(4, {
        var x: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        unsafe { p[4] = 4; }
        x[1][1]
    });
    chk(5, {
        var x: [2][3]i32 = [[0, 0, 0], [0, 0, 0]];
        var p: ptr i32 = (&x[0][0]) as ptr i32;
        unsafe { p[5] = 5; }
        x[1][2]
    });
    var r: c_int = io.printf("OK\n");
    return 0;
}