// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931004-1.c
// tags: portable c89 needs-libc
// c-note: struct tag tiny is renamed Tiny; the (long) 123 argument
// c-note: becomes (123 as c_long).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Tiny { c: i32 }
fn f(n: i32, x: Tiny, y: Tiny, z: Tiny, l: c_long) -> void {
    if (x.c != 10) {
        abort();
    }
    if (y.c != 11) {
        abort();
    }
    if (z.c != 12) {
        abort();
    }
    if (l != (123 as c_long)) {
        abort();
    }
}
fn main() -> i32 {
    var xa: [3]Tiny = [Tiny { c: 0 }, Tiny { c: 0 }, Tiny { c: 0 }];
    xa[0].c = 10;
    xa[1].c = 11;
    xa[2].c = 12;
    f(3, xa[0], xa[1], xa[2], 123 as c_long);
    exit(0);
    return 0;
}
