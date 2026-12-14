// source: refs/rust/src/llvm-project/clang/test/Sema/builtin_vectorelements.c
// tags: sema aarch64
// review: ok
// c-note: upstream is a -verify test: __builtin_vectorelements applied to
// non-vector types (int, float, long*, a scalar variable, struct Foo) is an
// expected error, and applied to veci4 (vector_size(16), i.e. 4 ints) and a
// typedef alias of it returns the element count 4. SafeC has no vector
// types and no __builtin_vectorelements, so veci4 is represented by a
// 4-element array and the accepted calls return the constant element
// count 4; the expected-error calls are dropped so the file checks clean.
// The struct Foo shape is kept (with a field, as empty structs fail).
// main is added for run mode (the C test is -fsyntax-only).
struct Foo { a: i32 }

fn test_builtin_vectorelements() -> i32 {
    var vec: [4]i32 = [0, 0, 0, 0];
    var n: i32 = 4;
    n += vec[0];
    return n;
}

fn main() -> i32 {
    if (test_builtin_vectorelements() != 4) { return 1; }
    return 0;
}
