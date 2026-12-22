// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr49186.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the ULL constant is built through a u64 helper because
// c-note: large c_ulonglong literals hit the checker literal
// c-note: range; nested ternaries become if/else.
extern "C" {
    fn abort() -> void;
}
fn ull(x: u64) -> c_ulonglong {
    return x as c_ulonglong;
}
fn main() -> i32 {
    var x: i32 = 0;
    var uv: c_ulonglong = ull(0x1000000001);
    if (uv < (0x80 as c_ulonglong)) {
        x = 1;
    } else if (uv < (0x800 as c_ulonglong)) {
        x = 2;
    } else {
        x = 3;
    }
    if (x != 3) {
        abort();
    }
    return 0;
}
