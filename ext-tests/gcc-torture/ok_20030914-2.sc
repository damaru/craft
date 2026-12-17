// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030914-2.c
// tags: portable c89 needs-libc
// c-note: the unused C varargs tail (...) is dropped (SafeC has no direct
// c-note: variadic form here and the only call passes no extra arguments);
// c-note: gs is never written, so it is a const instead of a var global.
struct s { i: [18]i32 }
const gs: s = s { i: [0, ..] };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(pa: s, pb: i32) -> i32 {
    return pb;
}
fn main() -> i32 {
    if (f(gs, 4660) != 4660) {
        abort();
    }
    exit(0);
    return 0;
}
