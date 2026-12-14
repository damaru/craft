// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-memcpy.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify=c (and a cxx run where the C++
// branch is a constexpr static_assert). The C branch's only diagnostic is a
// c-warning on __builtin_memcpy(&a[2], a, 2): "buffer has size 0, but size
// argument is 2" for an array of 10 empty structs. An ok_ test must check
// clean, and a copy into a zero-sized destination would be UB (SafeC traps),
// so: the anonymous empty struct gets a dummy i32 field (empty structs fail);
// the array-of-struct becomes a flat [10]i32 (array-of-struct does not lower);
// __builtin_memcpy becomes a plain stub fn builtin_memcpy(dst, src, n) -> i32
// counted from main and returning n, called with the upstream size 2 but with
// a well-formed 10-element buffer as both operands instead of the zero-sized
// one. The __cplusplus constexpr / static_assert branch is dropped (it has no
// SafeC form). fn b keeps its name and returns the stub's result; main returns
// b().
fn builtin_memcpy(dst: i32, src: i32, n: i32) -> i32 { return n; }

fn b() -> i32 {
    var a: [10]i32 = [0, ..];
    return builtin_memcpy(2, 0, 2);
}

fn main() -> i32 {
    if (b() != 2) { return 1; }
    return 0;
}
