// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931004-5.c
// tags: portable c89 needs-libc
// c-note: struct Tiny is passed by value; short field comparisons carry
// c-note: explicit c_short casts.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Tiny { c: c_short, d: c_short }
fn f(n: i32, x: Tiny, y: Tiny, z: Tiny, l: c_long) -> void {
    if (x.c != (10 as c_short)) {
        abort();
    }
    if (x.d != (20 as c_short)) {
        abort();
    }
    if (y.c != (11 as c_short)) {
        abort();
    }
    if (y.d != (21 as c_short)) {
        abort();
    }
    if (z.c != (12 as c_short)) {
        abort();
    }
    if (z.d != (22 as c_short)) {
        abort();
    }
    if (l != (123 as c_long)) {
        abort();
    }
}
fn main() -> i32 {
    var x: [3]Tiny = [Tiny { c: 0, d: 0 }, ..];
    x[0].c = 10 as c_short;
    x[1].c = 11 as c_short;
    x[2].c = 12 as c_short;
    x[0].d = 20 as c_short;
    x[1].d = 21 as c_short;
    x[2].d = 22 as c_short;
    f(3, x[0], x[1], x[2], 123 as c_long);
    exit(0);
    return 0;
}
