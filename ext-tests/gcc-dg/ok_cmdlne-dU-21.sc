// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dU-21.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -nostdinc -P -dU; #define/#ifdef resolved by
// c-note: hand: ASTRING is "There", MACROARGS(x) is x, so
// c-note: MACROARGS(hello) ASTRING expands to "hello There"; BSTRING is
// c-note: undefined so the #ifdef branch drops. The -dU dump lines are
// c-note: #define ASTRING There / #define MACROARGS(A) A / #undef BSTRING,
// c-note: recorded here; SafeC has no preprocessor output to dump.
fn main() -> i32 {
    return 0;
}
