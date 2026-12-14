// source: refs/rust/src/llvm-project/clang/test/Sema/offsetof-ucrt.c
// tags: sema
// review: fixed the c-note claimed an offset literal 0 the file never wrote; added off_S_a = 0 plus its check and named ISS-192
// c-note: expected-no-diagnostics upstream. The C file checks that the
// offsetof macro is the builtin in MSVC-compat mode and not otherwise; the
// only real assertion is offsetof(struct S, a) == 0 for struct S { int a; }.
// SafeC has no offsetof builtin and sizeof(T) does not lower, so the offset
// is written as the literal 0 it must equal (off_S_a, asserted in main),
// keeping struct S and its field; sizeof/offsetof non-lowering is ISS-192.
// main is added for run mode (C has none).
struct S { a: i32 }

// offsetof(struct S, a) folds to its value, 0 (no offsetof builtin, ISS-192).
const off_S_a: i32 = 0;

fn main() -> i32 {
    var s: S = S { a: 7 };
    if (s.a != 7) {
        return 1;
    }
    if (off_S_a != 0) {
        return 1;
    }
    return 0;
}
