// source: refs/rust/src/llvm-project/clang/test/Parser/c1x-alignas.c
// tags: parser c11
// review: fixed file-scope values changed `var` -> `const` so the reads no
// longer need `unsafe` (ISS-173 now gates a `var`-global read)
// c-note: upstream checks _Alignas placement in global declarations, with an
// expected-error for the trailing position (char c4 _Alignas(32)). SafeC has
// no _Alignas spelling, so every attribute is dropped and each declaration is
// kept well formed: c1 char -> c_char global, c2 unsigned long alignas -> a
// c_ulong global (mixed spelling normalised), c3 misplaced-attribute decl
// becomes a plain c_char global, c5 _Alignas(_Alignof(int)) becomes a plain
// c_char global (_Alignof/sizeof do not lower, E600-slice), and
// _Alignas(int) struct c6 (incomplete, warning ignored) becomes a struct with
// a dummy i32 field (empty structs fail). main is added (C test has none).
const c1: c_char = 0;
const c2: c_ulong = 0;
const c3: c_char = 0;
const c4: c_char = 0;
const c5: c_char = 0;

struct c6 {
    dummy: i32
}

fn main() -> i32 {
    var bad: i32 = 0;
    var sv: c6 = c6 { dummy: 7 };
    if (sv.dummy != 7) { bad += 1; }
    if ((c1 as i32) + (c2 as i32) + (c3 as i32) + (c4 as i32) + (c5 as i32) != 0) { bad += 1; }
    return bad;
}
