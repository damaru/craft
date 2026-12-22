// source: refs/rust/src/llvm-project/clang/test/Sema/default.c
// tags: sema
// review: ok
// c-note: upstream expects one error: a `default:` label outside a switch
// inside f5's if. An ok_ file must be well formed, so the default label
// becomes a match default arm, keeping the if shape: f5 returns 0 when
// z is nonzero (the arm body) and 1 otherwise. main added; C has none.
fn f5(z: i32) -> i32 {
    if (z != 0) {
        match (z) {
            default => { return 0; }
        }
    }
    return 1;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f5(1) != 0) { bad += 1; }
    if (f5(0) != 1) { bad += 1; }
    return bad;
}
