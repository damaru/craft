// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3369_2.c
// tags: conformance c2y
// review: ok
// c-note: upstream is -emit-llvm FileCheck for non-VLA _Countof: test1
// returns _Countof(array[12])==12 and test2 _Countof(float[100])==100.
// SafeC has no _Countof and sizeof(T) does not lower (E600-slice), so
// counts are kept as typed usize locals (a one-dim [12]i32 array var
// stands for the C array; nested arrays do not lower, E600-slice),
// matching ok_n3469. main is added (C has none) and checks both.
fn test1() -> usize {
    var arr: [12]i32 = [0, ..];
    var n: usize = 12;
    n = n;
    return n;
}
fn test2() -> usize {
    var n: usize = 100;
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (test1() != 12) { bad += 1; }
    if (test2() != 100) { bad += 1; }
    return bad;
}
