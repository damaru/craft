// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/cmdlne-dD.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess with -dD -traditional-cpp; test only checks that -dD dumps #define directives without failing. The object-like macro objlike (obj like) and function-like macro funlike(like) (fun like) are macro definitions with no surviving code, so they are dropped by hand; main added (preprocess-only file).
fn main() -> i32 {
    return 0;
}
