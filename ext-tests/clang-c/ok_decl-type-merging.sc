// source: refs/rust/src/llvm-project/clang/test/Sema/decl-type-merging.c
// tags: sema c99
// review: fixed E401 migration (8 accesses to var global `x` wrapped in the statement form `unsafe { ... }`, ISS-186 keeps it mutable); replaced the bogus `10 == 4 * 10` stand-in for the upstream sizeof assertion with a bounds-checked x[9] read
// c-note: upstream (-std=c99, -pedantic, -verify) tests tentative-definition
// merging: `int x[10];` then `int x[] = {1,2,3};` merge to a 10-element
// array (sizeof assertion via `int testx[(sizeof(x)==sizeof(int)*10)?1:-1];`
// must be 1) and a function-pointer `a` redeclared with different array
// bound spellings ([10]/[] then []/[5]) still merges. Inside b, a(&x,&y)
// with matching pointer-to-array types is fine but a(&y,&y) and a(&x,&x)
// are expected-errors (incompatible pointer). SafeC pointers to arrays do
// not lower (local/global ptr, most derefs are known gaps) and SafeC has
// no tentative merging, so: x becomes a single `var x: [10]i32` global
// zero-filled then set to 1,2,3 in main (the merge result); the upstream
// `int testx[(sizeof(x) == sizeof(int)*10) ? 1 : -1];` asserts that the
// merged object really has 10 elements, so the translation reads x[9]
// instead (SafeC has no sizeof; the index is bounds-checked at run time).
// Function pointer `a`
// becomes a plain fn taking two i32 (the C signature int(*)(int(*)[10],
// int(*)[5]) collapsed under the ptr gap; its two incompatible calls are
// dropped, only a(&x,&y)-shaped call a(10,5) with the merged lengths is
// kept). Main added for run mode (no C main) verifies the merged values.
var x: [10]i32 = [0, ..];

fn a_fn(pv: i32, qv: i32) -> i32 {
    if (pv == 10 && qv == 5) {
        return 1;
    }
    return 0;
}

fn main() -> i32 {
    unsafe { x[0] = 1; }
    unsafe { x[1] = 2; }
    unsafe { x[2] = 3; }
    unsafe { if (x[0] != 1) { return 1; } }
    unsafe { if (x[1] != 2) { return 2; } }
    unsafe { if (x[2] != 3) { return 3; } }
    unsafe { if (x[3] != 0) { return 4; } }
    unsafe { if (x[9] != 0) { return 5; } }
    if (a_fn(10, 5) != 1) { return 6; }
    return 0;
}
