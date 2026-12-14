// source: refs/rust/src/llvm-project/clang/test/Parser/c99.c
// tags: parser c99
// review: fixed file-scope values changed `var` -> `const` so the reads no
// longer need `unsafe` (ISS-173 now gates a `var`-global read)
// c-note: upstream (-verify, pedantic) expects an error for
// `double _Imaginary foo` (imaginary types unsupported) and ext-warnings
// for _Complex and _Bool. SafeC has no imaginary/complex type, so foo and
// bar are plain f64 with the imaginary part dropped. `_Bool baz` becomes
// i32 0/1: a bool local/global does not lower yet. Diagnostics have no
// SafeC equivalent. Main added for run mode (no C main).
var foo: f64 = 0.0;
var bar: f64 = 0.0;
const baz: i32 = 0;

fn main() -> i32 {
    if (baz != 0) {
        return 1;
    }
    return 0;
}
