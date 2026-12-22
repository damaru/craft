// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57344-4.c
// tags: portable c99 needs-libc gcc-ext
// c-note: packed bit-fields become plain c_longlong/c_char fields
// c-note: (the stored value fits the 54-bit field); the zero-width
// c-note: bit-field and empty asm barrier are dropped, as are the
// c-note: noinline/noclone attributes. The global array s is
// c-note: renamed sg (struct tag S and variable share a namespace).
// c-note: The large literal is held in c_longlong-typed locals
// c-note: (a cast suffix on it would be E313). var global accesses
// c-note: are in unsafe.
extern "C" {
    fn abort() -> void;
}
struct S { a: c_longlong, b: c_longlong, c: c_char }
var sg: [2]S = [S { a: 0, b: 0, c: 0 }, ..];
var i: i32 = 0;
fn foo(x: c_longlong) -> void {
    var expv: c_longlong = -1220975898975746;
    if (x != expv) {
        abort();
    }
}
fn main() -> i32 {
    var bv: c_longlong = -1220975898975746;
    unsafe {
        var t: S = S { a: 0, b: bv, c: 0 };
        sg[1] = t;
        while (i < 1) {
            var got: c_longlong = sg[1].b;
            foo(got);
            i += 1;
        }
        return 0;
    }
}
