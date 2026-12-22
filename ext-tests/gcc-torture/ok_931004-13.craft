// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931004-13.c
// tags: portable c89 needs-libc
// c-note: struct tag tiny is renamed Tiny; the (long) 123 argument
// c-note: becomes (123 as c_long).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct Tiny { c: c_char, d: c_char, e: c_char, f: c_char }
fn f(n: i32, x: Tiny, y: Tiny, z: Tiny, l: c_long) -> void {
    if (x.c != (10 as c_char)) {
        abort();
    }
    if (x.d != (20 as c_char)) {
        abort();
    }
    if (x.e != (30 as c_char)) {
        abort();
    }
    if (x.f != (40 as c_char)) {
        abort();
    }
    if (y.c != (11 as c_char)) {
        abort();
    }
    if (y.d != (21 as c_char)) {
        abort();
    }
    if (y.e != (31 as c_char)) {
        abort();
    }
    if (y.f != (41 as c_char)) {
        abort();
    }
    if (z.c != (12 as c_char)) {
        abort();
    }
    if (z.d != (22 as c_char)) {
        abort();
    }
    if (z.e != (32 as c_char)) {
        abort();
    }
    if (z.f != (42 as c_char)) {
        abort();
    }
    if (l != (123 as c_long)) {
        abort();
    }
}
fn main() -> i32 {
    var xa: [3]Tiny = [Tiny { c: 0, d: 0, e: 0, f: 0 }, Tiny { c: 0, d: 0, e: 0, f: 0 }, Tiny { c: 0, d: 0, e: 0, f: 0 }];
    xa[0].c = 10 as c_char;
    xa[0].d = 20 as c_char;
    xa[0].e = 30 as c_char;
    xa[0].f = 40 as c_char;
    xa[1].c = 11 as c_char;
    xa[1].d = 21 as c_char;
    xa[1].e = 31 as c_char;
    xa[1].f = 41 as c_char;
    xa[2].c = 12 as c_char;
    xa[2].d = 22 as c_char;
    xa[2].e = 32 as c_char;
    xa[2].f = 42 as c_char;
    f(3, xa[0], xa[1], xa[2], 123 as c_long);
    exit(0);
    return 0;
}
