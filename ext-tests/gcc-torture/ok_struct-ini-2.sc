// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/struct-ini-2.c
// tags: portable c89 needs-libc
// c-note: C bit-fields (a:4, unnamed :4, b:4, c:4) become plain i32
// c-note: fields a/b/c; the test only checks the packed integer values
// c-note: 2/3/4, which fit the 4-bit widths, and asserts no layout.
struct Bits { a: i32, b: i32, c: i32 }
const x: Bits = Bits { a: 2, b: 3, c: 4 };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    if (x.a != 2) {
        abort();
    }
    if (x.b != 3) {
        abort();
    }
    if (x.c != 4) {
        abort();
    }
    exit(0);
    return 0;
}
