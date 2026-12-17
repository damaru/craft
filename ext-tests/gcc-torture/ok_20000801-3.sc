// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000801-3.c
// tags: portable c99 needs-libc
// c-note: reading the var global s is inside unsafe. empty struct type named empty; designated initialiser becomes a
// c-note: struct literal in named fields (omitted e is zero-filled).
struct empty { }
struct st {
    i: i32,
    e: empty,
    i2: i32,
}
var s: st = st { i: 0, i2: 1 };
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn main() -> i32 {
    unsafe {
        if (s.i2 == 1) {
            exit(0);
        } else {
            abort();
        }
    }
    return 0;
}
