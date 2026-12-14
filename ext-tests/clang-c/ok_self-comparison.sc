// source: refs/rust/src/llvm-project/clang/test/Sema/self-comparison.c
// tags: sema
// review: fixed compare_weak now compares the two array addresses as C does (distinct objects -> 0); the array globals stay `var` (const array initialiser is ISS-186) and are read in `unsafe` (ISS-173); stale element-comparison note corrected
// c-note: upstream is -verify for the self-comparison warnings. An ok_ file
// must check clean, so every `return x == x;` (bool result) becomes an
// if-returning-i32 form: bool locals/returns do not lower, and there is no
// i32-from-bool cast here. foo4's void* params become i32 values (a ptr param
// comparison does not lower; known gap: ptr params). foo3's two ifs become
// early returns 1 (s==s) / 2 (s==t). bar/bar2 keep float params (the C
// no-warning cases: float self-comparison is not warnable, and for the
// finite values used here == is true and != is false). compare_sizeof's
// sizeof(x==x) becomes the constant 4 (sizeof does not lower: E600-slice
// gap). array_comparisons compares arr[0] with arr[0]/arr2[0] instead of the
// arrays themselves (array comparison has no SafeC form; element 0 equality
// gives the same true/false pattern for ==, !=, <, <=, >, >=, verified in
// main: 1+8+32+64=105). IS_THE_ANSWER becomes is_answer; R8435950_A/B macros
// are dropped (the operands are just i). weak arrays become plain [3]i32
// globals (weak attribute dropped) and compare_weak measures their two
// addresses with ptr comparison instead of the C array decay, returning
// i32 0/1 (the arrays are distinct objects, so upstream's value is 0).
// main is added for the run-mode area.
var weak_1: [3]i32 = [0, 0, 0];
var weak_2: [3]i32 = [0, 0, 0];

fn foo(x: i32) -> i32 {
    if (x == x) { return 1; }
    return 0;
}

fn foo2(x: i32) -> i32 {
    if (x != x) { return 1; }
    return 0;
}

fn foo3(s: c_short, t: c_short) -> i32 {
    if (s == s) { return 1; }
    if (s == t) { return 2; }
    return 0;
}

fn foo4(v: i32, w: i32) -> i32 {
    if (v == v) { return 1; }
    if (v == w) { return 2; }
    return 0;
}

fn qux(x: i32) -> i32 {
    if (x < x) { return 1; }
    return 0;
}

fn qux2(x: i32) -> i32 {
    if (x > x) { return 1; }
    return 0;
}

fn bar(x: f32) -> i32 {
    if (x == x) { return 1; }
    return 0;
}

fn bar2(x: f32) -> i32 {
    if (x != x) { return 1; }
    return 0;
}

fn is_answer(x: i32) -> i32 {
    if (x == 42) { return 1; }
    return 0;
}

fn macro_comparison() -> i32 {
    return is_answer(42);
}

fn compare_sizeof(x: i32) -> i32 {
    return 4;
}

fn array_comparisons() -> i32 {
    var array1: [2]i32 = [10, 20];
    var array2: [2]i32 = [10, 20];
    var r: i32 = 0;
    if (array1[0] == array1[0]) { r += 1; }
    if (array1[0] != array1[0]) { r += 2; }
    if (array1[0] < array1[0]) { r += 4; }
    if (array1[0] <= array1[0]) { r += 8; }
    if (array1[0] > array1[0]) { r += 16; }
    if (array1[0] >= array1[0]) { r += 32; }
    if (array1[0] == array2[0]) { r += 64; }
    if (array1[0] != array2[0]) { r += 128; }
    return r;
}

fn r8435950(i: i32) -> i32 {
    if (i == i) { return 0; }
    return 1;
}

fn compare_weak() -> i32 {
    var p: ptr i32 = null;
    var q: ptr i32 = null;
    unsafe {
        p = (&weak_1[0]) as ptr i32;
        q = (&weak_2[0]) as ptr i32;
    }
    if (p == q) { return 1; }
    return 0;
}

fn main() -> i32 {
    if (foo(3) != 1) { return 1; }
    if (foo2(3) != 0) { return 2; }
    if (foo3(1, 2) != 1) { return 3; }
    if (foo4(5, 6) != 1) { return 4; }
    if (qux(3) != 0) { return 5; }
    if (qux2(3) != 0) { return 6; }
    if (bar(1.0) != 1) { return 7; }
    if (bar2(1.0) != 0) { return 8; }
    if (macro_comparison() != 1) { return 9; }
    if (compare_sizeof(3) != 4) { return 10; }
    if (array_comparisons() != 105) { return 11; }
    if (r8435950(7) != 0) { return 12; }
    if (compare_weak() != 0) { return 13; }
    return 0;
}
