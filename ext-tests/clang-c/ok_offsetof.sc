// source: refs/rust/src/llvm-project/clang/test/Parser/offsetof.c
// tags: parser
// review: ok
// c-note: upstream is a 7-line -verify parser test: both lines are
// expected-error (missing ')' and `->` form rejected). Per the ok_
// contract the file is made well formed keeping the shape: struct a
// keeps its nested `x[2]` folded to lane fields (struct field that is
// an array fails E600-slice), `__builtin_offsetof(struct a, x)` becomes
// the explicit offset 0 (nested struct is the first field) and the
// `x->b` row becomes the well-formed `x.b` offset 0 as i32 values in
// main. No offsetof builtin exists in SafeC. main added (C has none).
struct a_inner { b: i32 }
struct a { x0: a_inner, x1: a_inner }

fn main() -> i32 {
    var bad: i32 = 0;
    var v: a = a { x0: a_inner { b: 0 }, x1: a_inner { b: 0 } };
    var off_x: i32 = 0;
    var off_b: i32 = 0;
    if (off_x != 0) { bad += 1; }
    if (off_b != 0) { bad += 1; }
    if (v.x0.b != 0) { bad += 1; }
    return bad;
}
