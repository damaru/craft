// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010610-1.c
// tags: portable c99
// c-note: (bool)1 is the array length 1; the empty default switch arm
// c-note: becomes a match default arm.
fn main() -> i32 {
    var arr: [1]bool = [false];
    match arr[0] {
        default => { }
    }
    return 0;
}