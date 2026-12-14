// source: refs/rust/src/llvm-project/clang/test/Sema/typedef-redef.c
// tags: sema
// review: fixed E401 migration: 4 accesses to the mutable var globals `a`, `y` wrapped in the statement form `unsafe { ... }`
// c-note: upstream expects a typedef-redefinition error (`const int x` then
// `int x`) and two redefinition errors for `y` (`int`, `float`, `double`).
// An ok_ file must check clean, so each name keeps one well-formed type: `x`
// keeps the first (const int) spelling as an item-level `const`, `y` stays
// `i32`, and the conflicting redefinitions are dropped. The `extern x a;`
// declarations become plain `var`s because SafeC has no extern globals, and
// are initialised from `x` inside main instead of at item level (an
// item-level initialiser cannot use a shift/cast forms freely; `x` itself is
// a plain literal here). main is added for the run-mode area.
const x: i32 = 3;

var a: i32 = 0;
var y: i32 = 0;

fn main() -> i32 {
    unsafe { a = x; }
    unsafe { y = 5; }
    unsafe { return y - 5 + a - x; }
}
