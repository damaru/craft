// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/line4.c
// tags: portable needs-cpp
// c-note: dg-do compile; tests #line with and without macros
// c-note: for the line number and the __LINE__ expansions they
// c-note: produce. SafeC has no preprocessor, so every #line
// c-note: and __LINE__ is resolved by hand: '#line 44' then
// c-note: enum { i = __LINE__ } gives i = 44; '#define L 90'
// c-note: with '#line L' then enum { j = __LINE__ } gives
// c-note: j = 90; '#line 16' makes the next line (array1)
// c-note: line 17, array2 line 18, array3 (__LINE__) line 19.
// c-note: The ternary size checks (== 44 / == 90 / == 19 ? 1 :
// c-note: -1) all take the 1 branch, so all three arrays have
// c-note: length 1. extern abort is declared in C but unused;
// c-note: dropped. main is added (compile-only C file).
var array1: [1]i32 = [0];
var array2: [1]i32 = [0];
var array3: [1]i32 = [0];

fn main() -> i32 {
    return 0;
}
