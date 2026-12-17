// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ccmp-tree-1.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the OPS/ARGS macros are expanded by hand; the noipa attributes
// c-note: are dropped. C-only V(x) (volatile statement expression) drops
// c-note: its volatile, so each rn body matches tn; comparisons convert
// c-note: to i32 through bi(). sizeof(vals)/sizeof(vals[0]) folds to 6.

extern "C" {
    fn abort() -> void;
}
const vals: [6]i32 = [-4, 0, 3, 31, 32, 33];
fn bi(bv: bool) -> i32 {
    if (bv) { return 1; }
    return 0;
}
fn t1(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return (bi(a < b) & bi(c < d)) & (bi(e < f) & bi(g < h));
}
fn r1(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return (bi(a < b) & bi(c < d)) & (bi(e < f) & bi(g < h));
}
fn t2(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return (bi(a < b) | bi(c < d)) | (bi(e < f) | bi(g < h));
}
fn r2(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return (bi(a < b) | bi(c < d)) | (bi(e < f) | bi(g < h));
}
fn t3(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return (bi(a < b) | bi(c < d)) & (bi(e < f) & bi(g < h));
}
fn r3(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return (bi(a < b) | bi(c < d)) & (bi(e < f) & bi(g < h));
}
fn t4(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return (bi(a < b) & bi(c < d)) | (bi(e < f) | bi(g < h));
}
fn r4(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return (bi(a < b) & bi(c < d)) | (bi(e < f) | bi(g < h));
}
fn t5(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return ((bi(a < b) & bi(c < d)) & (bi(e < f) & bi(g < h))) & ((bi(a < c) & bi(b < d)) & (bi(e < g) & bi(f < h)));
}
fn r5(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return ((bi(a < b) & bi(c < d)) & (bi(e < f) & bi(g < h))) & ((bi(a < c) & bi(b < d)) & (bi(e < g) & bi(f < h)));
}
fn t6(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return (bi((a as c_uint) < (b as c_uint)) & bi(c < d)) & (bi(e < f) & bi((g as c_uint) < (h as c_uint)));
}
fn r6(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return (bi((a as c_uint) < (b as c_uint)) & bi(c < d)) & (bi(e < f) & bi((g as c_uint) < (h as c_uint)));
}
fn t7(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return (bi(a == 3) & bi(b == 31)) & (bi(c == 32) & bi(d == -4));
}
fn r7(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return (bi(a == 3) & bi(b == 31)) & (bi(c == 32) & bi(d == -4));
}
fn main() -> i32 {
    for (var i0: i32 = 0; i0 < 6; i0 += 1) {
        for (var i1: i32 = 0; i1 < 6; i1 += 1) {
            for (var i2: i32 = 0; i2 < 6; i2 += 1) {
                for (var i3: i32 = 0; i3 < 6; i3 += 1) {
                    var a: i32 = vals[i0 as usize];
                    var b: i32 = vals[i1 as usize];
                    var c: i32 = vals[i2 as usize];
                    var d: i32 = vals[i3 as usize];
                    var e: i32 = vals[i3 as usize];
                    var f: i32 = vals[i0 as usize];
                    var g: i32 = vals[i2 as usize];
                    var h: i32 = vals[i1 as usize];
                    if (t1(a, b, c, d, e, f, g, h) != r1(a, b, c, d, e, f, g, h)) { abort(); }
                    if (t2(a, b, c, d, e, f, g, h) != r2(a, b, c, d, e, f, g, h)) { abort(); }
                    if (t3(a, b, c, d, e, f, g, h) != r3(a, b, c, d, e, f, g, h)) { abort(); }
                    if (t4(a, b, c, d, e, f, g, h) != r4(a, b, c, d, e, f, g, h)) { abort(); }
                    if (t5(a, b, c, d, e, f, g, h) != r5(a, b, c, d, e, f, g, h)) { abort(); }
                    if (t6(a, b, c, d, e, f, g, h) != r6(a, b, c, d, e, f, g, h)) { abort(); }
                    if (t7(a, b, c, d, e, f, g, h) != r7(a, b, c, d, e, f, g, h)) { abort(); }
                }
            }
        }
    }
    return 0;
}
