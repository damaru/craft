// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920428-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the GNU nested function f with goto to the enclosing
// c-note: __label__ l1 (and its trampoline) becomes a direct condition:
// c-note: f returns 0 normally and i == 2 jumps to l1, which falls to
// c-note: return 1. Implicit-int s/x/main are normalized; && is kept.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn s(i: i32) -> i32 {
    if (i > 0) {
        if (i == 2) {
            return 1;
        }
        return 0;
    }
    return 1;
}
fn x() -> i32 {
    return (((s(0) == 1) && (s(1) == 0)) && (s(2) == 1)) as i32;
}
fn main() -> i32 {
    if (x() != 1) {
        abort();
    }
    exit(0);
    return 0;
}
