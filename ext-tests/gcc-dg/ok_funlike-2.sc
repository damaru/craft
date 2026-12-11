// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/funlike-2.c
// tags: portable needs-cpp
// c-note: dg-do preprocess (traditional cpp); tests nested commas and
// c-note: parens in object-like nestled macro args: f(x)=x, g(x,y)= x y
// c-note: expand f((1))=1, f((1,2))=2 (comma op), g(,(1))=1 (empty arg),
// c-note: g((1,2),+3)=5, so none of the #if != guards fires a #error.
// c-note: Hand-expanded (SafeC has no preprocessor); no code remains,
// c-note: only main (compile-only C file, no main originally).
fn main() -> i32 {
    return 0;
}
