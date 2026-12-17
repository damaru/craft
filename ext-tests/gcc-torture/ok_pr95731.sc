// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr95731.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa attributes are dropped. The (i & bit) ? -123 : 456
// c-note: argument values are computed once into locals with the C
// c-note: types (i32 for x/y/z/w, c_longlong for u/v), and the C &&/||
// c-note: results and the i == 52 / i == 32 / i != 15 comparisons are
// c-note: explicit 0/1 i32 values.
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32, y: i32, z: i32, w: i32, u: c_longlong, v: c_longlong) -> i32 {
    var r: i32 = 0;
    if (x >= 0 && y >= 0 && z < 0 && u < (0 as c_longlong) && w >= 0 && v < (0 as c_longlong)) {
        r = 1;
    }
    return r;
}
fn bar(x: i32, y: i32, z: i32, w: i32, u: c_longlong, v: c_longlong) -> i32 {
    var r: i32 = 0;
    if (u >= (0 as c_longlong) && x >= 0 && y >= 0 && v < (0 as c_longlong) && z >= 0 && w >= 0) {
        r = 1;
    }
    return r;
}
fn baz(x: i32, y: i32, z: i32, w: i32, u: c_longlong, v: c_longlong) -> i32 {
    var r: i32 = 0;
    if (x >= 0 || u < (0 as c_longlong) || y >= 0 || v < (0 as c_longlong) || z >= 0 || w >= 0) {
        r = 1;
    }
    return r;
}
fn main() -> i32 {
    for (var i: i32 = 0; i < 64; i += 1) {
        var xv: i32 = 456;
        if ((i & 1) != 0) {
            xv = 0 - 123;
        }
        var yv: i32 = 456;
        if ((i & 2) != 0) {
            yv = 0 - 123;
        }
        var zv: i32 = 456;
        if ((i & 4) != 0) {
            zv = 0 - 123;
        }
        var wv: i32 = 456;
        if ((i & 8) != 0) {
            wv = 0 - 123;
        }
        var uv: c_longlong = 456 as c_longlong;
        if ((i & 16) != 0) {
            uv = (0 - 123) as c_longlong;
        }
        var vv: c_longlong = 456 as c_longlong;
        if ((i & 32) != 0) {
            vv = (0 - 123) as c_longlong;
        }
        var av: i32 = foo(xv, yv, zv, wv, uv, vv);
        var bv: i32 = bar(xv, yv, zv, wv, uv, vv);
        var cv: i32 = baz(xv, yv, zv, wv, uv, vv);
        var ea: i32 = 0;
        if (i == 52) {
            ea = 1;
        }
        var eb: i32 = 0;
        if (i == 32) {
            eb = 1;
        }
        var ec: i32 = 0;
        if (i != 15) {
            ec = 1;
        }
        if (av != ea || bv != eb || cv != ec) {
            abort();
        }
    }
    return 0;
}
