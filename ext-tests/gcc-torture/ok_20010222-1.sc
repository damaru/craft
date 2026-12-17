// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010222-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const a: [2]i32 = [18, 6];

fn main() -> i32 {
    var b: i32 = (-3 * a[0] - 3 * a[1]) / 12;
    if b != -6 {
        abort();
    }
    exit(0);
    return 0;
}
