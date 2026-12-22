// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57344-2.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: packed bit-fields become plain i32/c_char fields (the
// c-note: stored value -3161 fits the 22-bit field); the zero-width
// c-note: bit-field and empty asm barrier are dropped, as are the
// c-note: noinline/noclone attributes. The global array s is
// c-note: renamed sg (struct tag S and variable share a namespace).
// c-note: var global accesses are in unsafe.
extern "C" {
    fn abort() -> void;
}
struct S { a: i32, b: i32, c: c_char }
var sg: [2]S = [S { a: 0, b: 0, c: 0 }, ..];
var i: i32 = 0;
fn foo(x: i32) -> void {
    if (x != -3161) {
        abort();
    }
}
fn main() -> i32 {
    unsafe {
        var t: S = S { a: 0, b: -3161, c: 0 };
        sg[1] = t;
        while (i < 1) {
            var bv: i32 = sg[1].b;
            foo(bv);
            i += 1;
        }
        return 0;
    }
}
