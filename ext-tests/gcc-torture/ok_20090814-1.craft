// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20090814-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline attributes dropped. int (*a)[2] flattened to a ptr i32 base
// c-note: pointer; &(*a)[i] becomes &ap[idx]. Globals gi/ga set in unsafe.
var gi: i32 = 0;
var ga: [2]i32 = [0, 0];
extern "C" {
    fn abort() -> void;
}
fn bar(a: ptr i32) -> i32 {
    var ap: ptr i32 = a;
    unsafe {
        return *ap;
    }
}
fn foo(a: ptr i32) -> i32 {
    var ap: ptr i32 = a;
    unsafe {
        var idx: usize = gi as usize;
        return bar((&ap[idx]) as ptr i32);
    }
}
fn main() -> i32 {
    unsafe {
        ga[0] = 0 - 1;
        ga[1] = 42;
        gi = 1;
        if (foo((&ga[0]) as ptr i32) != 42) {
            abort();
        }
    }
    return 0;
}
