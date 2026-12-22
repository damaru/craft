// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr110954-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the comparison macro is inlined; the bool value and its negation
// c-note: are sequenced as i32 0/1 values because | is not defined on bool.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var f: i32 = 0;
    var cmp: i32 = (f < 0) as i32;
    var nc: i32 = if (cmp != 0) { 0 } else { 1 };
    var d: i32 = cmp | nc;
    if (d != 1) {
        abort();
    }
    return 0;
}
