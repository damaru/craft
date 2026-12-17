// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/widechar-1.c
// tags: portable c99 needs-libc needs-cpp
// c-note: the wide literal L'\400' has no SafeC spelling; its value
// c-note: 256 (octal 400) becomes a c_int const, so C is nonzero and
// c-note: zero is !C, i.e. 0, as the #if resolution in C gives.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const wch: c_int = 256;
fn main() -> i32 {
    var zero: i32 = 0;
    if (wch != 0) {
        zero = 0;
    } else {
        zero = 256;
    }
    if (zero != 0) {
        abort();
    }
    exit(0);
    return 0;
}
