// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931005-1.c
// tags: portable c89 needs-libc
// c-note: K&R parameter s1 normalized to T; the anonymous typedef struct
// c-note: becomes a named struct item.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct T { x: c_char }
fn f(s1: T) -> T {
    var s1a: T = T { x: 0 };
    s1a.x = s1.x;
    return s1a;
}
fn main() -> i32 {
    var s1a: T = T { x: 0 };
    var s1b: T = T { x: 0 };
    s1a.x = 100 as c_char;
    s1b = f(s1a);
    if (s1b.x != (100 as c_char)) {
        abort();
    }
    exit(0);
    return 0;
}
