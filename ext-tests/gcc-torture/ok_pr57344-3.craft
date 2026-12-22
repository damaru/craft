// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57344-3.c
// tags: portable c99 needs-libc gcc-ext
// c-note: packed bit-fields become plain c_longlong/c_char fields
// c-note: (the stored value fits the 22-bit field); the zero-width
// c-note: bit-field and empty asm barrier are dropped, as are the
// c-note: noinline/noclone attributes. The global array s is
// c-note: renamed sg (struct tag S and variable share a namespace).
// c-note: var global accesses are in unsafe.
extern "C" {
    fn abort() -> void;
}
struct S { a: c_longlong, b: c_longlong, c: c_char }
var sg: [2]S = [S { a: 0, b: 0, c: 0 }, ..];
var i: i32 = 0;
fn foo(x: c_longlong) -> void {
    var expv: c_longlong = -3161;
    if (x != expv) {
        abort();
    }
}
fn main() -> i32 {
    unsafe {
        var t: S = S { a: 0, b: -3161, c: 0 };
        sg[1] = t;
        while (i < 1) {
            var bv: c_longlong = sg[1].b;
            foo(bv);
            i += 1;
        }
        return 0;
    }
}
