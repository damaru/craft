// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr48973-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the 1-bit signed bit-field f has no SafeC form: it is a
// c-note: plain i32 and the stored value is masked to the 1-bit
// c-note: signed range (-1 when the assigned value is nonzero odd,
// c-note: else 0), which is what C stores; -1U is (0 - 1) as c_uint;
// c-note: s is a var global written inside unsafe.
struct S { f: i32 }
var s: S = S { f: 0 };
const v: i32 = 0 - 1;
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_uint) -> void {
    if (x != ((0 - 1) as c_uint)) {
        abort();
    }
}
fn main() -> i32 {
    unsafe {
        if ((v & 1) > 0) {
            s.f = -1;
        } else {
            s.f = 0;
        }
        foo(s.f as c_uint);
    }
    return 0;
}
