// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011130-2.c
// tags: portable c89
// c-note: the typedefs become named structs S0/S1. bar is an extern
// c-note: "C" declaration (the float p is cast to i32 at the call). All
// c-note: reads through x and the pointer arithmetic on q and r are
// c-note: inside unsafe; (*q - o) converts the c_uchar with as f32.
struct S0 {
    a: c_uchar,
    b: c_uchar
}
struct S1 {
    c: ptr S0,
    d: i32,
    e: c_uint,
    f: [3]ptr c_uchar,
    g: ptr void
}
extern "C" {
    fn bar(v: i32, p: ptr void) -> i32;
}
fn foo(x: ptr S1, y: f32) -> i32 {
    var h: ptr S0 = null;
    var m: i32 = 0;
    var l: i32 = 0;
    var n: f32 = y;
    var o: f32 = 0.0;
    var p: f32 = 0.0;
    var q: ptr c_uchar = null;
    var r: [3]ptr c_uchar = [null, null, null];
    var xd: i32 = 0;
    var xe: c_uint = 0;
    unsafe {
        h = (*x).c;
        m = (*h).a as i32;
        l = (*h).b as i32;
        xd = (*x).d;
        xe = (*x).e;
    }
    if (xd == 8) {
        var j: i32 = 0;
        while (j < (xe as i32)) {
            var k: i32 = 0;
            while (k < 3) {
                n = y;
                o = 0.0;
                var off: i32 = j;
                if (m != 0) {
                    off = (xe as i32) - 1 - j;
                }
                unsafe {
                    q = (*x).f[k as usize] + (off as usize);
                    p = (((*q) as f32) - o) * y / (n - o);
                }
                if (0.0 > p) {
                    p = 0.0;
                }
                if (y < p) {
                    p = y;
                }
                if (l != 0) {
                    var rk: ptr c_uchar = r[k as usize];
                    unsafe {
                        p = rk[p as i32 as usize] as f32;
                    }
                }
                var xg: ptr void = null;
                unsafe {
                    xg = (*x).g;
                }
                bar(p as i32, xg);
                k += 1;
            }
            j += 1;
        }
    }
    return 1;
}
