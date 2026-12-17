// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931004-9.c
// tags: portable c89 needs-libc
// c-note: struct Tiny is passed by value; char field comparisons cast the
// c-note: int literals to c_char.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Tiny { c: c_char, d: c_char }
fn f(n: i32, x: Tiny, y: Tiny, z: Tiny, l: c_long) -> void {
    if (x.c != (10 as c_char)) {
        abort();
    }
    if (x.d != (20 as c_char)) {
        abort();
    }
    if (y.c != (11 as c_char)) {
        abort();
    }
    if (y.d != (21 as c_char)) {
        abort();
    }
    if (z.c != (12 as c_char)) {
        abort();
    }
    if (z.d != (22 as c_char)) {
        abort();
    }
    if (l != (123 as c_long)) {
        abort();
    }
}
fn main() -> i32 {
    var x: [3]Tiny = [Tiny { c: 0, d: 0 }, ..];
    x[0].c = 10 as c_char;
    x[1].c = 11 as c_char;
    x[2].c = 12 as c_char;
    x[0].d = 20 as c_char;
    x[1].d = 21 as c_char;
    x[2].d = 22 as c_char;
    f(3, x[0], x[1], x[2], 123 as c_long);
    exit(0);
    return 0;
}
