// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/medce-1.c
// tags: portable c89 needs-libc
// c-note: the C switch has case 1 nested inside the if (0) block of
// c-note: case 0 (a Duff-style nested case label): for x == 0 that
// c-note: whole block is dead, and for x == 1 execution jumps straight
// c-note: to bar(). match spells exactly that: arm 0 is empty (the
// c-note: dead link_error() call is dropped, its extern kept) and
// c-note: arm 1 calls bar(). The static ok is a var global set/read
// c-note: inside unsafe.
extern "C" {
    fn abort() -> void;
    fn link_error() -> void;
}
var ok: i32 = 0;
fn bar() -> void {
    unsafe {
        ok = 1;
    }
}
fn foo(x: i32) -> void {
    match (x) {
        0 => {
        }
        1 => {
            bar();
        }
        default => {
        }
    }
}
fn main() -> i32 {
    foo(1);
    var ov: i32 = 0;
    unsafe {
        ov = ok;
    }
    if (ov == 0) {
        abort();
    }
    return 0;
}
