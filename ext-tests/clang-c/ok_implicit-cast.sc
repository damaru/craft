// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-cast.c
// tags: sema
// review: ok
// c-note: upstream (-verify) has test1/test2 returning
// `cf ? "abc" : 0` / `cf ? 0 : "abc"` as char* (a null-vs-string
// conditional, well-formed C) and baz returning ((void)0, f = 1.4f) with
// an expected warning about the float-to-int conversion changing 1.4 to
// 1. SafeC: char* returns are `str` (str has no == or length, and a null
// char* has no str form), so a string literal returns itself and the 0
// arm becomes "" (empty str, the null stand-in); test1/test2 return i32
// branch codes (0 for the requested string arm, 1 for the 0 arm) built
// from the same conditional shape instead of the strings themselves.
// baz: mixed int arithmetic is E300 so the conversion is explicit
// `as i32`, the comma expression is sequenced, and the 1.4f becomes 1.4;
// `f` is a local i32 and the result is 1. Added main for run mode
// (upstream has none).
fn test1(cf: i32) -> i32 {
    return if (cf != 0) { 0 } else { 1 };
}

fn test2(cf: i32) -> i32 {
    return if (cf != 0) { 1 } else { 0 };
}

fn baz() -> i32 {
    var fv: f32 = 1.4;
    var f: i32 = fv as i32;
    return f;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test1(1) != 0) { bad += 1; }
    if (test1(0) != 1) { bad += 1; }
    if (test2(1) != 1) { bad += 1; }
    if (test2(0) != 0) { bad += 1; }
    if (baz() != 1) { bad += 1; }
    return bad;
}
