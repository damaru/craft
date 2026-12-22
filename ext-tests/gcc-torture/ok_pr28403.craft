// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr28403.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline attributes are dropped. The global named
// c-note: global is renamed glob. C foo falls off the end (result
// c-note: unused); it returns 0. The hex ULL literal
// c-note: 0x123456789abcdefULL is composed from 16-bit chunks
// c-note: (literals above i32 max are E313 even cast to u64). The var
// c-note: global glob is written/read in unsafe blocks.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
type ull = c_ulonglong;
var glob: i32 = 0;
fn foo(x1: i32, x2: i32, x3: i32, x4: i32, x5: i32, x6: i32, x7: i32, x8: i32) -> i32 {
    unsafe {
        glob = x1 + x2 + x3 + x4 + x5 + x6 + x7 + x8;
    }
    return 0;
}
fn bar(x: ull) -> ull {
    foo(1, 2, 1, 3, 1, 4, 1, 5);
    unsafe {
        return x >> (glob as c_ulonglong);
    }
}
fn main() -> i32 {
    var v: ull = ((((291 as u64) * (65536 as u64) + (17767 as u64)) * (65536 as u64) + (35243 as u64)) * (65536 as u64) + (52719 as u64)) as ull;
    var expected: ull = v >> (18 as c_ulonglong);
    if (bar(v) != expected) {
        abort();
    }
    exit(0);
    return 0;
}
