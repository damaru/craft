// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr60822.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the huge fill arrays keep their sizes ([800000] and
// c-note: [900000] c_char, zero-filled with [0, ..]). Avg reads
// c-note: p->a/p->b through a local pointer copy as (*p).field
// c-note: in unsafe, and the (long long) conversion and >> 17
// c-note: are explicit c_longlong operations. The var global
// c-note: struct x is accessed in unsafe. The noinline/noclone
// c-note: attribute is dropped and __builtin_abort is abort.
extern "C" {
    fn abort() -> void;
}
struct X { fill0: [800000]c_char, a: i32, fill1: [900000]c_char, b: i32 }
var x: X = X { fill0: [0, ..], a: 0, fill1: [0, ..], b: 0 };
fn avg(p: ptr X, s: i32) -> i32 {
    var av: i32 = 0;
    var bv: i32 = 0;
    unsafe {
        var pp: ptr X = p;
        av = (*pp).a;
        bv = (*pp).b;
    }
    var sumv: c_longlong = ((av + bv) as c_longlong);
    var prod: c_longlong = (s as c_longlong) * sumv;
    return ((prod >> 17) as i32);
}
fn main() -> i32 {
    unsafe {
        x.a = 1 << 17;
        x.b = 2 << 17;
    }
    var xp: ptr X = null;
    unsafe {
        xp = (&x) as ptr X;
    }
    if (avg(xp, 1) != 3) {
        abort();
    }
    return 0;
}
