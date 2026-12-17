// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920612-2.c
// tags: portable c89 gcc-ext needs-libc
// c-note: The nested GNU function a is hoisted to item level (the
// c-note: trampoline requirement is dropped); its parameter is var
// c-note: because the C body assigns to it. i++, x-- become statements.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn a(var x: i32) -> i32 {
    while (x != 0) { x -= 1; }
    return x;
}
fn main() -> i32 {
    var i: i32 = 0;
    if (a(2) != 0) { abort(); }
    exit(0);
    return 0;
}
