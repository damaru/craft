// source: refs/rust/src/llvm-project/clang/test/Parser/parmvardecl_conversion.c
// tags: parser
// review: ok
// c-note: upstream (expected-no-diagnostics) is `void f(int p[]) { p++; }` --
// an array parameter decays to a pointer so p++ is legal. Known gap: local /
// global ptr and derefs do not lower, and assigning to a param is E003, so the
// decayed parameter becomes an i32 index/pointer-offset: f returns p+1
// instead of mutating the parameter. main is added (C has none).
fn f(p: i32) -> i32 {
    var q: i32 = p;
    q += 1;
    return q;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f(41) != 42) { bad += 1; }
    if (f(0) != 1) { bad += 1; }
    if (f(-1) != 0) { bad += 1; }
    return bad;
}
