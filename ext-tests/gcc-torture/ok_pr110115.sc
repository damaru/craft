// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr110115.c
// tags: portable c89
// c-note: var globals a/b are read and borrowed only inside unsafe; the
// c-note: ptr parameter is copied to a local before indexed writes in
// c-note: unsafe; switch becomes match on the i32 value of a ('f' is 102).
var ga: i32 = 0;
var gb: c_schar = 0;
fn foo(e: ptr c_schar, f: i32) -> i32 {
    var ee: ptr c_schar = e;
    var d: i32 = 0;
    while (d < f) {
        unsafe {
            ee[d] = 0;
        }
        d += 1;
    }
    return d;
}
fn bar(e: c_schar, f: i32) -> i32 {
    var h: [20]c_schar = [0, ..];
    var i: i32 = foo((&h[0]) as ptr c_schar, f);
    return i;
}
fn baz() -> i32 {
    var av: i32 = 0;
    unsafe {
        av = ga;
    }
    match (av) {
        102 => {
            return 0;
        }
        default => {
            return 0 - 1;
        }
    }
}
fn main() -> i32 {
    var k: [3]ptr c_schar = [null, ..];
    var d: i32 = 0;
    while ((bar(8 as c_schar, 15) - 15 + d) < 1) {
        unsafe {
            var idx: i32 = baz() + 1;
            k[idx] = (&gb) as ptr c_schar;
        }
        d += 1;
    }
    unsafe {
        *k[0] = 0 - *k[0];
    }
    return 0;
}
