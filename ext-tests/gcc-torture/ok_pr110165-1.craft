// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr110165-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the signed 1-bit field t is used only as integer packing, so it
// c-note: becomes a plain i32 field; the stored value is normalized to the
// c-note: 1-bit signed truncation (-1 for odd inputs, else 0) in main, which
// c-note: preserves the nonzero test in f. The C struct/tag and the inner
// c-note: variable t share a name, so the local is tt; noinline dropped.
extern "C" {
    fn abort() -> void;
}
struct sb { t: i32 }
fn f(t: sb, var a: i32, b: i32) -> i32 {
    var bd: i32 = t.t;
    if (bd != 0) {
        a = a | b;
    }
    return a;
}
fn main() -> i32 {
    for (var i: i32 = 0 - 1; i <= 1; i += 1) {
        var av: i32 = 16;
        var bv: i32 = 15;
        var cv: i32 = av | bv;
        var fv: i32 = if ((i & 1) != 0) { 0 - 1 } else { 0 };
        var tt: sb = sb { t: fv };
        var r: i32 = f(tt, av, bv);
        var exp: i32 = if (i != 0) { av | bv } else { av };
        if (exp != r) {
            abort();
        }
    }
    return 0;
}
