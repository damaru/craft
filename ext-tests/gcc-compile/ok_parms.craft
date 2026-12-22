// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/parms.c
// tags: portable c89 needs-cpp gcc-ext
// c-note: K&R definition normalised (all parameters and the
// c-note: return are implicit int). The alloca macro is dropped:
// the incidental alloca(8) becomes a local [8]c_char buffer
// c-note: whose address is passed to the implicit foo call, given
// c-note: an extern "C" shape matching its call site.
extern "C" {
    fn foo(p: ptr void) -> void;
}
fn x(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, i: i32, j: i32, k: i32, l: i32, m: i32, n: i32, o: i32, p: i32, q: i32, r: i32, s: i32, t: i32, u: i32, v: i32, x: i32, y: i32) -> i32 {
    var buf: [8]c_char = [0, ..];
    foo((&buf[0]) as ptr void);
    return a + b + c + d + e + f + g + h + i + j + k + l + m + n + o + p + q + r + s + t + u + v + x + y;
}
