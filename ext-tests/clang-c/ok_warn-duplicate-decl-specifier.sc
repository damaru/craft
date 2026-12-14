// source: refs/rust/src/llvm-project/clang/test/Sema/warn-duplicate-decl-specifier.c
// tags: sema warn-duplicate-decl-specifier
// review: ok
// c-note: upstream expects duplicate-'const'/'volatile' warnings for
// `const const int i`, the multiple-address-space warning for the two
// __attribute__((address_space(1))) on j, and duplicate const/volatile
// warnings for `volatile const volatile const int x`. SafeC has no
// duplicate specifiers, volatile, or address_space attributes, so the
// duplicate qualifiers/attributes are dropped and each declaration keeps
// its single well-formed shape: a named const with the C value. main is
// added aggregating the values (upstream is -fsyntax-only, no main).
const i_val: i32 = 12;
const j_val: i32 = 12;
const x_val: i32 = 1;

fn main() -> i32 {
    var bad: i32 = 0;
    if (i_val != 12) { bad += 1; }
    if (j_val != 12) { bad += 1; }
    if (x_val != 1) { bad += 1; }
    return bad;
}
