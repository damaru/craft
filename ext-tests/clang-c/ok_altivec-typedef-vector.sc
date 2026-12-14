// source: refs/rust/src/llvm-project/clang/test/Parser/altivec-typedef-vector.c
// tags: parser altivec powerpc
// review: ok
// c-note: expected-no-diagnostics upstream. The C test is a parser check: a
// typedef named `vector` is followed by a brace initialiser. SafeC has no
// Altivec `vector` type specifier, so the typedef is a plain i32 alias and
// `vector unsigned int v = {0}` is the scalar initialisation `var v: vector =
// 0`. The C function `test` is renamed `check_vector` because `test` is a
// reserved SafeC item name. main is added for the run-mode area.
type vector = i32;

fn check_vector() -> void {
    var v: vector = 0;
}

fn main() -> i32 {
    check_vector();
    return 0;
}
