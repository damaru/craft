// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010518-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn add(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, i: i32, j: i32, k: i32, l: i32, m: i32) -> i32 {
    return a + b + c + d + e + f + g + h + i + j + k + l + m;
}

fn main() -> i32 {
    if add(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13) != 91 {
        abort();
    }
    exit(0);
    return 0;
}
