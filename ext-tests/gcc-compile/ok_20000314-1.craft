// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000314-1.c
// tags: portable c89
// c-note: the anonymous struct gets the name anon_s; -i is sequenced as
// c-note: an explicit index. A return 0 is added after the if (C main
// c-note: falling off the end returns 0).
struct anon_s { a: [5]c_char }
var p: ptr anon_s = null;
fn main() -> i32 {
    var i: i32 = -1;
    var v: c_char = 0;
    unsafe {
        v = (*p).a[(-i) as usize];
    }
    if (v != 0) {
        return 1;
    }
    return 0;
}
