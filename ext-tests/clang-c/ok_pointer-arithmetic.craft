// source: refs/rust/src/llvm-project/clang/test/Parser/pointer-arithmetic.c
// tags: parser
// review: ok
// c-note: upstream expects errors for test5 (a+b, both int*) and test6
// (1-a): ptr parameters/returns and pointer arithmetic do not lower in
// the C emitter (E600-slice), and assigning to a parameter is E003, so
// every pointer becomes an integer offset (i32): test1 returns a+1,
// test2 returns 1+a, test3 returns a-1, test4 returns a-b, and the two
// upstream-error bodies become the well-formed offset differences
// test5: a-b and test6: 1-a kept with the same signatures. `test` is
// not used as a name here (test1..test6 are fine); the offset
// parameters are copied nowhere — each body is a single return
// expression. fn main() -> i32 is added because the C test has none.
fn test1(a: i32) -> i32 { return a + 1; }

fn test2(a: i32) -> i32 { return 1 + a; }

fn test3(a: i32) -> i32 { return a - 1; }

fn test4(a: i32, b: i32) -> i32 { return a - b; }

fn test5(a: i32, b: i32) -> i32 { return a - b; }

fn test6(a: i32) -> i32 { return 1 - a; }

fn main() -> i32 {
    if (test1(0) != 1) { return 1; }
    if (test2(0) != 1) { return 2; }
    if (test3(2) != 1) { return 3; }
    if (test4(5, 2) != 3) { return 4; }
    if (test5(5, 2) != 3) { return 5; }
    if (test6(0) != 1) { return 6; }
    return 0;
}
