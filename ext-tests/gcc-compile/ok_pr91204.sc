// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr91204.c
// tags: portable c89
// c-note: the compound assignment through the global array is
// c-note: expanded inside unsafe with explicit parentheses.
var a: i32 = 0;
var b: i32 = 0;
var c: [64]i32 = [0, ..];
fn foo() -> void {
    unsafe {
        for (var i: i32 = 2; i < 64; i += 1) {
            c[i] = c[i] & (b ^ c[i] ^ c[i - 2]);
        }
    }
}
