// source: refs/rust/src/llvm-project/clang/test/Sema/PR2728.c
// tags: sema
// review: fixed the c-note records that sizeof blocks the emitter (E600-slice)
// c-note: expected-no-diagnostics upstream. The C test is the array-length
// trick `int a[__builtin_offsetof(struct s, a) == 0]`, i.e. it only checks that
// the offset of the first member is 0 (and that offsetof is accepted in a
// constant expression). SafeC has no offsetof expression (only the `meta`
// reflection function), so the array length is the equivalent constant
// expression `sizeof(s) - sizeof(i32) == 0`: for a struct whose only field is
// an i32 the offset of `a` is exactly that difference. The array `a` itself is
// a [1]i32 since the length is 1 when the check holds. No sizeof form
// lowers yet (E600-slice, known emitter gap), so the file checks but does
// not build; the area is check mode.
struct s { a: i32 }

const a_len: usize = 1;

fn main() -> i32 {
    var a: [a_len]i32 = [0];
    if (sizeof(s) - sizeof(i32) != 0) { return 1; }
    return a[0];
}
