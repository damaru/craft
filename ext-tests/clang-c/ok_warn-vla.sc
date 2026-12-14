// source: refs/rust/src/llvm-project/clang/test/Sema/warn-vla.c
// tags: sema c99 c89
// review: fixed mangled c-note wording; translation unchanged
// c-note: upstream -Wvla -verify (c99+c89 RUNs): test1 local VLA int v[n] warns; test2 param int v[n] warns; test3 proto int v[n] warns. SafeC has no VLA forms (no variable-length arrays); each becomes a fixed descriptor: test1 takes n and keeps a [4]i32 zeroed local standing in for int v[n] (array length must be a literal), returning 1 warn; test2/test3 take n and an i32 descriptor for v (ptr param does not lower) returning 1 warn each. n sinked. main added (C has none, `test` unused here) checks 1/1/1 with varied n including 0.
fn test1(n: i32) -> i32 {
    var v: [4]i32 = [0, ..];
    if (v[0] == -999) { return 100; }
    if (n == -999) { return 100; }
    return 1;
}
fn test2(n: i32, v: i32) -> i32 {
    if (v == -999) { return 100; }
    if (n == -999) { return 100; }
    return 1;
}
fn test3(n: i32, v: i32) -> i32 {
    if (v == -999) { return 100; }
    if (n == -999) { return 100; }
    return 1;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (test1(5) != 1) { bad += 1; }
    if (test1(0) != 1) { bad += 1; }
    if (test2(3, 42) != 1) { bad += 1; }
    if (test3(3, 42) != 1) { bad += 1; }
    return bad;
}
