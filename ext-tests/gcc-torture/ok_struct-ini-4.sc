// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/struct-ini-4.c
// tags: portable c89 needs-libc
// c-note: the struct tag and the variable share the name s in C; in
// c-note: SafeC they would collide, so the struct is named SS and the
// c-note: variable stays s. The designated initializer sets only c
// c-note: (a is written as zeros: compile-time literals need all fields).
struct SS { a: [3]i32, c: [3]i32 }
const s: SS = SS { a: [0, 0, 0], c: [1, 2, 3] };
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    if (s.c[0] != 1) {
        abort();
    }
    exit(0);
    return 0;
}
