// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr110252-4.c
// tags: portable c89 needs-libc
// c-note: globals are read into locals inside unsafe and b is written back
// c-note: inside unsafe; the logical operators and precedence are sequenced
// c-note: explicitly with parentheses.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gb: i32 = 2;
var gc: i32 = 2;
fn main() -> i32 {
    var av: i32 = 0;
    var bv: i32 = 0;
    var cv: i32 = 0;
    unsafe {
        av = ga;
        bv = gb;
        cv = gc;
    }
    var t1: i32 = bv - (((1 != 0) && (cv != 0)) as i32);
    var t2: i32 = if ((t1 != 0) || ((cv & bv) != 0)) { 1 } else { 0 };
    var t3: i32 = av ^ t2;
    var t4: i32 = 1 % t3;
    var res: i32 = ~t4;
    var bv2: i32 = 0;
    unsafe {
        gb = res;
        bv2 = gb;
    }
    if (bv2 < 0 - 1) {
        abort();
    }
    return 0;
}
