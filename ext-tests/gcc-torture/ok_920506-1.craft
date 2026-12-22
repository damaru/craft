// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920506-1.c
// tags: portable c89 needs-libc
// c-note: *p++ in the switch head is sequenced explicitly (read, then
// c-note: increment) with a c-note-worthy split; switch becomes match
// c-note: and the global array access is inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

var l: [2]i32 = [0, 1];
fn main() -> i32 {
    var p: ptr i32 = null;
    var v: i32 = 0;
    unsafe { p = (&l[0]) as ptr i32; v = *p; p = p + 1; }
    match (v) {
        0 => { exit(0); }
        1 => {}
        2 => {}
        3 => {}
        4 => {}
        default => {}
    }
    abort();
    return 0;
}
