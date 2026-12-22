// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr78436.c
// tags: portable c89 needs-libc gcc-ext
// c-note: bit-fields become plain c_long/c_schar fields (1193165 fits the
// c-note: 24-bit field, so no truncation is observable); __attribute__
// c-note: noinline/noclone annotations are dropped; global s in unsafe.
struct S { a: c_long, b: c_schar }
var s: S = S { a: 0 as c_long, b: 0 as c_schar };
extern "C" {
    fn abort() -> void;
}
fn foo() -> void {
    unsafe {
        s.b = 0 as c_schar;
        s.a = (0 as c_long) - (1193165 as c_long);
    }
}
fn main() -> i32 {
    unsafe {
        foo();
        if (s.b != 0 as c_schar) {
            abort();
        }
    }
    return 0;
}
