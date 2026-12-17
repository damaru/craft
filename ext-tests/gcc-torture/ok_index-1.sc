// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/index-1.c
// tags: portable c89 needs-libc
// c-note: The file-scope array is a const [40]i32. The long index expression
// c-note: is cast to usize for the array indexing.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const a: [40]i32 = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39];
fn f(n: c_long) -> i32 {
    var idx: usize = (n - 100000) as usize;
    return a[idx];
}
fn main() -> i32 {
    if (f(100030) != 30) {
        abort();
    }
    exit(0);
    return 0;
}
