// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930713-1.c
// tags: portable c89 needs-libc
// c-note: typedef struct { char x; } T becomes struct T; K&R f(s1)
// c-note: normalized to (T) and returns a fresh zero-initialised T.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct T { x: c_char }
fn f(s1_in: T) -> T {
    var s1a: T = T { x: 0 };
    s1a.x = 17 as c_char;
    return s1a;
}
fn main() -> i32 {
    var s1a: T = T { x: 0 };
    var s1b: T = T { x: 0 };
    s1a.x = 13 as c_char;
    s1b = f(s1a);
    if (s1a.x != (13 as c_char) || s1b.x != (17 as c_char)) {
        abort();
    }
    exit(0);
    return 0;
}
