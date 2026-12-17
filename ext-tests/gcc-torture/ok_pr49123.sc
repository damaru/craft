// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr49123.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the 1-bit signed bit-field f has no SafeC form: it is a
// c-note: plain i32 and the stored value is masked to the 1-bit
// c-note: signed range (-1 when assigned true, else 0), which is
// c-note: what C stores; -1U is (0 - 1) as c_uint; s is a var
// c-note: global accessed inside unsafe; static is dropped.
struct S { f: i32 }
var s: S = S { f: 0 };
const v: i32 = 0 - 1;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    unsafe {
        if (v < 0) {
            s.f = -1;
        } else {
            s.f = 0;
        }
        if ((s.f as c_uint) != ((0 - 1) as c_uint)) {
            abort();
        }
    }
    return 0;
}
