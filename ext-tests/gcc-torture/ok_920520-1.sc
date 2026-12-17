// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920520-1.c
// tags: portable c89 needs-libc
// c-note: K&R definitions normalized to typed params; fall-through
// c-note: case 8/case 500 share one arm via an or-pattern.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn foo(bar: ptr i32) -> void {
    unsafe { *bar = 8; }
}
fn bugger() -> i32 {
    var oldDepth: i32 = 0;
    var newDepth: i32 = 0;
    foo((&oldDepth) as ptr i32);
    match (oldDepth) {
        8 | 500 => { newDepth = 8; }
        5000 => { newDepth = 500; }
        default => { newDepth = 17; }
    }
    return newDepth - oldDepth;
}
fn main() -> i32 {
    if (bugger() != 0) { abort(); }
    exit(0);
    return 0;
}
