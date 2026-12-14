// source: refs/rust/src/llvm-project/clang/test/Sema/annotate.c
// tags: sema attributes
// review: fixed c-note: the four annotated locals x/x2/z/z2 and both `+= 1` are kept, plus `x += z` for the builtin_annotation
// c-note: upstream checks `annotate`/`clang::annotate` attribute arguments
// (string literal required) and `__builtin_annotation` argument rules. SafeC has
// no attributes and no `__builtin_annotation`, so all attribute applications are
// dropped and the annotate(1) error declarations removed; the well-formed body
// remains: the four annotated locals x/x2/z/z2 are declared, `x2 += 1` and
// `z2 += 1` are kept, `x += z` stands for `w = __builtin_annotation(z, "foo")`,
// and the annotate()/annotate(1) error forms are dropped. The `float *a`
// parameter lowers as a `ptr f32` and is
// not dereferenced. main is added for the run-mode area.
fn foo(a: ptr f32) -> void {
    var x: i32 = 0;
    var x2: i32 = 0;
    x2 += 1;
    var z: i32 = 0;
    var z2: i32 = 0;
    z2 += 1;
    x += z;
}

fn main() -> i32 {
    return 0;
}
