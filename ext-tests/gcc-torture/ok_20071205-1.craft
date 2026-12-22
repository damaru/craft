// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20071205-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32) -> i32 {
    return ((x << 8) & 65535) | 255;
}
fn main() -> i32 {
    if (foo(0x32) != 0x32ff || foo(0x174) != 0x74ff) {
        abort();
    }
    return 0;
}
