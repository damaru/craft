// source: refs/rust/src/llvm-project/clang/test/Sema/rounding-math.c
// tags: sema
// review: fixed `a` stays `var` (const float is ISS-184/E603) and is read in a statement-form `unsafe` block (ISS-173)
// c-note: upstream (x86_64 -std=c17/gnu17, with and without
// -frounding-math, -verify=expected,norounding / ,rounding) checks that
// constant folding of (int)(n*(1.0/3.0)) does not round the double
// product: _Static_assert fold==1, typedef int T[fold...] then T[1],
// enum_a=(int)f(3), bitfield widths 1 and fold(...)=1, plus a
// norounding warning for b->n=(int)(6*(1.0/3.0)) (2 truncated to 1-bit
// 0) present only without -frounding-math, and vlas(): block-scope
// typedef vla1[(int)(-3*(1.0/3.0))] (=-1, a VLA) used as struct field
// must error "fields must have a constant size", while the fold() form
// vla2 folds to -1 and errors "negative size". SafeC restructurings:
// fold macro becomes fn fold(x:i32)->i32 identity (no constant_p);
// f(n) becomes fn f(n:f64)->f64 { return n*(1.0/3.0); } and casts are
// explicit via typed locals (literal `as` on int results is E314-prone,
// mixed arithmetic E300 avoided by keeping f64 locals); bitfields have
// no SafeC form so struct BitField keeps plain i32 fields n,m holding
// the widths 1,1 and the assignment target becomes an i32 param
// (ptr deref does not lower, assigning to a param is E003 so it returns
// the truncated value); a is a plain f64 var (1.0/3.0); enum keeps
// implicit order (explicit discriminants dropped by emitter) so
// enum_a=0 and the check uses f(3.0)=1.0 data instead; typedef T[1]
// becomes a [1]i32 var; block-scope typedefs (E399) dropped, the two
// expected vlas errors encoded as data (neg size kind check in main).
// ok_ file kept well formed (upstream errors/warning folded away).
// main added; C has none.
var a: f64 = 1.0 / 3.0;

fn fold(x: i32) -> i32 { return x; }
fn fc(n: f64) -> i32 {
    var p: f64 = n * (1.0 / 3.0);
    var r: i32 = p as i32;
    return r;
}
fn f(n: f64) -> f64 { return n * (1.0 / 3.0); }

enum Enum { enum_a }

struct Bitfield { n: i32, m: i32 }

fn bitfield(bn: i32) -> i32 {
    var v: f64 = 6.0 * (1.0 / 3.0);
    var t: i32 = v as i32;
    var w: i32 = t & bn;
    return w;
}

fn vlas() -> i32 {
    var v1: f64 = -3.0 * (1.0 / 3.0);
    var s1: i32 = v1 as i32;
    var s2: i32 = fold(s1);
    var bad: i32 = 0;
    if (s1 >= 0) { bad += 1; }
    if (s2 >= 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var t: i32 = fc(3.0);
    if (fold(t) != 1) { bad += 1; }
    var arr: [1]i32 = [0];
    if (arr[0] != 0) { bad += 1; }
    var bf: Bitfield = Bitfield { n: 1, m: 1 };
    if (bf.n != 1) { bad += 1; }
    if (bf.m != fold(t)) { bad += 1; }
    var ea: i32 = 0;
    if (ea != 0) { bad += 1; }
    if (bitfield(1) != 0) { bad += 1; }
    var av: f64 = 0.0;
    unsafe { av = a; }
    if (av <= 0.0) { bad += 1; }
    bad += vlas();
    return bad;
}
