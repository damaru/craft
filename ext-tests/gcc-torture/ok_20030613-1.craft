// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030613-1.c
// tags: portable c89 needs-cpp needs-libc
// c-note: #define COMPLEX struct CS expanded to struct CS; static dropped;
// c-note: while (--y > 0) rewritten as y -= 1 then loop with y -= 1 at the
// c-note: end; bool return value of (b.x == b.y) becomes explicit 0/1 return;
// c-note: !c5p(x) becomes c5p(x) == 0; mutable parameter y is var.
struct CS {
    x: c_long,
    y: c_long,
}
extern "C" {
    fn abort() diverges;
}
fn CCID(x: CS) -> CS {
    var a: CS = CS { x: 0, y: 0 };
    a.x = x.x;
    a.y = x.y;
    return a;
}
fn CPOW(x: CS, var y: i32) -> CS {
    var a: CS = x;
    y -= 1;
    while (y > 0) {
        a = CCID(a);
        y -= 1;
    }
    return a;
}
fn c5p(x: CS) -> i32 {
    var a: CS = CPOW(x, 2);
    var b: CS = CCID(CPOW(a, 2));
    if (b.x == b.y) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    var x: CS = CS { x: -7, y: -7 };
    if (c5p(x) == 0) {
        abort();
    }
    return 0;
}
