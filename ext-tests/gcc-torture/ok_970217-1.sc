// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/970217-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: The array parameter int array[i++] decays to ptr i32; the
// c-note: i++ in the declarator dimension has no SafeC equivalent
// c-note: in a parameter declaration and is dropped, so sub returns
// c-note: i unchanged and the != 11 test in main is kept as written.
extern "C" {
    fn exit(status: c_int) -> void;
}
fn sub(i: i32, array: ptr i32) -> i32 {
    return i;
}
fn main() -> i32 {
    var array: [10]i32 = [0, ..];
    var r: i32 = sub(10, (&array[0]) as ptr i32);
    if (r != 11) {
        exit(1);
    }
    exit(0);
    return 0;
}
