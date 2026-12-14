// source: refs/rust/src/llvm-project/clang/test/Sema/vla-ext.c
// tags: sema
// review: ok
// c-note: upstream is -verify with -Wvla / -Wvla-extension under -std=c89 and
// -std=c99 runs; the only diagnostic is the expected-warning that a variable
// length array is a C99 feature (in C89) / the congratulatory -Wvla note (in
// C99), and the single function is `void func(int n) { int array[n]; (void)array; }`.
// SafeC has no variable-length array type, so the VLA becomes a fixed-size
// array [2]i32 zero-filled; `(void)array;` keeps its shape as a read of
// element 0 whose value is added to 0 so the array is not dead. func keeps
// its (int) -> void shape (n is unused, as in C apart from the bound).
// main is added (the C test has none) and calls func(2).
fn func(n: i32) -> void {
    var array: [2]i32 = [0, ..];
    var sink: i32 = 0;
    sink += array[0];
}

fn main() -> i32 {
    func(2);
    return 0;
}
