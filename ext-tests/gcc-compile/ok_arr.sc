// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/arr.c
// tags: portable c89
// c-note: K&R definition normalized; bar is an extern "C"
// c-note: declaration (called as a statement, result discarded).
// c-note: The local array is zero-initialized.
extern "C" {
    fn bar(a: i32, b: i32) -> i32;
}
fn foo(a: i32, b: i32, c: i32) -> i32 {
    bar(a, b);
    {
        var arr: [10]i32 = [0, ..];
        arr[c as usize] = b;
        bar(arr[0], arr[1]);
    }
    return 0;
}
