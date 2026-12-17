// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920909-1.c
// tags: portable c89 needs-libc
// c-note: Implicit-int f normalized to i32 params/return; switch arms
// c-note: become match arms returning the same values.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(a: i32) -> i32 {
    match (a) {
        0x402 => { return a + 1; }
        0x403 => { return a + 2; }
        0x404 => { return a + 3; }
        0x405 => { return a + 4; }
        0x406 => { return 1; }
        0x407 => { return 4; }
        default => { return 0; }
    }
}
fn main() -> i32 {
    if (f(1) != 0) { abort(); }
    exit(0);
    return 0;
}
