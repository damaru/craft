// source: refs/rust/src/llvm-project/clang/test/C/C99/n505.c
// tags: conformance c99
// review: ok
// c-note: upstream expects one warning (duplicate 'const' specifier)
// for `const const int i = 12;` and accepts the typedef form
// `typedef const int cint; const cint j = 12;` WG14 N505 (qualifiers
// are idempotent). SafeC has no duplicate-const spelling to warn on,
// so the ok_ file keeps the well-formed shape: i505 is a single
// const i32 = 12 (the repeated const dropped, which is exactly the
// idempotence the paper adds), cint505 is a type alias for i32, and
// j505 is a const of that alias initialised to 12. main is added
// (upstream C has none) and checks both values.
const i505: i32 = 12;

type cint505 = i32;

const j505: cint505 = 12;

fn main() -> i32 {
    var bad: i32 = 0;
    if (i505 != 12) { bad += 1; }
    if (j505 != 12) { bad += 1; }
    return bad;
}
