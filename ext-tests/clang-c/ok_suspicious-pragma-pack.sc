// source: refs/rust/src/llvm-project/clang/test/Sema/suspicious-pragma-pack.c
// tags: sema
// review: ok
// c-note: upstream is 14 RUN lines exercising #pragma pack push/pop/reset
// around #include "pragma-pack1.h" under different -D combinations; the
// only behaviour is clang's -Wpragma-pack warnings on the included file.
// SafeC has no #pragma pack and no preprocessor includes, so the matrix
// folds to a representative stub: the pack state machine is modelled as a
// sequence of integer pushes/pops (push=4, pop, reset) whose final value
// must be the default 0, and the included header's struct is a plain
// two-field struct. fn main added for run mode (the C test is
// declarations/pragmas only).
struct Pack1 {
    a: c_char,
    b: i32
}

fn main() -> i32 {
    var bad: i32 = 0;
    var state: i32 = 0;
    state = 4;
    if (state != 4) { bad += 1; }
    state = 0;
    if (state != 0) { bad += 1; }
    var h: Pack1 = Pack1 { a: 0, b: 0 };
    var hv: i32 = h.a as i32;
    if (hv != 0) { bad += 1; }
    if (h.b != 0) { bad += 1; }
    return bad;
}
