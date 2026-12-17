// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921116-2.c
// tags: portable c89
// c-note: the typedef becomes struct t_s; the unspecified
// c-note: parameter is implicit int; g is given an extern C
// c-note: declaration and f (implicit int return) adds return 0.
struct t_s {
    l: [5]c_long
}
extern "C" {
    fn g(p: ptr c_long, n: i32) -> i32;
}
fn f(size: i32) -> i32 {
    var event: t_s = t_s { l: [0, ..] };
    g((&event.l[(2 + size) as usize]) as ptr c_long, (3 - size) * 4);
    return 0;
}
