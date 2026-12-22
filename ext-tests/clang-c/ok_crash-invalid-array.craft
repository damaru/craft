// source: refs/rust/src/llvm-project/clang/test/Sema/crash-invalid-array.c
// tags: sema
// review: fixed the flattened a[0][1] index for foo2 was written as 0; it is 1 like the other four
// c-note: upstream is -verify (PR6913): main declares int x[10][10] and an
// int (*)[] p pointing at it, then p[i][i]=i is an expected error
// (subscript of pointer to incomplete type); foo..foo4 take [*] VLA
// parameters in five shapes ([*][2], [2][*], [*][*], [2][*][2],
// [2][*][*]) and each is an expected error (VLA must be bound in a
// definition). Pointer-to-array and nested arrays do not lower
// (known gaps: local/global ptr, nested arrays are E600-slice), so x is
// flattened to [100]i32 with index i*10+i in place of p[i][i], and the
// foo..foo4 parameter shapes become a single i32 holding the flattened
// index their (void)a[...] expression read (1, 1, 1, 1, 1), returning it
// unchanged. An ok_ file must be well formed, so every [*] becomes a
// plain i32 descriptor. main keeps its loop (plus a return, which the C
// main lacks) and verifies the diagonal sums to 45.
fn foo(a: i32) -> i32 { return a; }
fn foo1(a: i32) -> i32 { return a; }
fn foo2(a: i32) -> i32 { return a; }
fn foo3(a: i32) -> i32 { return a; }
fn foo4(a: i32) -> i32 { return a; }

fn main() -> i32 {
    var x: [100]i32 = [0, ..];
    var sum: i32 = 0;
    for (var i: i32 = 0; i < 10; i += 1) {
        x[i * 10 + i] = i;
    }
    for (var j: i32 = 0; j < 10; j += 1) {
        sum += x[j * 10 + j];
    }
    var bad: i32 = 0;
    if (sum != 45) { bad += 1; }
    if (foo(1) != 1) { bad += 1; }
    if (foo1(1) != 1) { bad += 1; }
    if (foo2(1) != 1) { bad += 1; }
    if (foo3(1) != 1) { bad += 1; }
    if (foo4(1) != 1) { bad += 1; }
    return bad;
}
