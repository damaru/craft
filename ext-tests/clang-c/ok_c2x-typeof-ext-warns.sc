// source: refs/rust/src/llvm-project/clang/test/Parser/c2x-typeof-ext-warns.c
// tags: parser c2x
// review: fixed file-scope values changed `var` -> `const` so the reads no
// longer need `unsafe` (ISS-173 now gates a `var`-global read)
// c-note: upstream is -verify across std modes: __typeof__(int) i,
// __typeof(int) _i, __typeof_unqual__(int) u, __typeof_unqual(int) _u
// are the conforming-extension spellings (no diagnostics), while
// typeof(i) j and typeof_unqual(j) k carry compat/extension warnings
// (and, pre-C23, the "expected function body after function declarator"
// error reading). SafeC has no typeof spellings, so each deduced type
// is written explicitly as i32 with the written initializer kept:
// i/_i/u/_u = 12 at file scope, j/k = 12 inside main (the pre-C23
// error reading of the same tokens is dropped keeping the well-formed
// declaration shape). main is added (C test has none) and sums all six.
const i: i32 = 12;

const _i: i32 = 12;

const u: i32 = 12;

const _u: i32 = 12;

fn main() -> i32 {
    var bad: i32 = 0;
    var j: i32 = 12;
    var k: i32 = 12;
    if (i + _i + u + _u + j + k != 72) { bad += 1; }
    return bad;
}
