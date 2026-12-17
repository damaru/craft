// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/vrp-7.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the 1-bit bit-field b is rewritten as a plain i32 field;
// c-note: foo only ever stores 0 or 1 (from the 0x10 mask test), so the
// c-note: masked-integer rewrite preserves the behaviour. The noinline
// c-note: attribute is dropped. t is a var global, so accesses are in
// c-note: unsafe.
struct T { b: i32 }
var t: T = T { b: 0 };
extern "C" {
    fn abort() -> void;
}
fn foo(f: i32) -> void {
    unsafe {
        if ((f & 0x10) != 0) {
            t.b = 1;
        } else {
            t.b = 0;
        }
    }
}
fn main() -> i32 {
    foo(0x10);
    unsafe {
        if (t.b == 0) {
            abort();
        }
    }
    return 0;
}
