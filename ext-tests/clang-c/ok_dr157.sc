// source: refs/rust/src/llvm-project/clang/test/C/drs/dr157.c
// tags: dr c89 c99 c11 c17 c2x
// review: ok
// c-note: upstream -verify: part 1 typedef-to-void param list is valid
// (dr157(dr157_1_t) ok); part 2 typedef-to-int main is valid; the
// redefinition of Int as long and the typedef-for-function-definition
// are expected-errors. SafeC ok_ keeps the well-formed shape: the
// typedef-to-void parameter synonym is dropped (a no-parameter fn is
// the same shape in SafeC, which has no void typedef), the typedef-to-
// int main becomes a plain i32-returning main returning 0, and both
// error shapes (redefinition, typedef-named definition head) are
// omitted so the file is well formed. main added for run mode (the C
// file has none that returns; its typedef-int main has an empty body).
fn dr157() -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (dr157() != 0) { bad += 1; }
    return bad;
}
