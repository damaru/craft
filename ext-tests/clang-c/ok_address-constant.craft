// source: refs/rust/src/llvm-project/clang/test/Sema/address-constant.c
// tags: sema
// review: fixed E401 migration: 1 access wrapped in the statement form `unsafe { ... }`; var globals `i`, `a`, `s`, ... (+1 more) kept mutable; the file-scope initialiser needs the same block (ISS-180 keeps the emit gap already noted); earlier review: pointed the build failure at ISS-165 ...
// c-note: expected-no-diagnostics upstream. The C emitter cannot lower the
// file-scope `array` item: its initialiser is wrapped in `unsafe { ... }`
// because `i`, `a` and `s` are `var` globals (E401), and a file-scope
// initialiser inside an unsafe block is the "not lowerable" gap (ISS-180;
// ISS-165 and ISS-166 fixed the pointer-valued elements themselves). The const
// alternatives are closed too: a const array initialiser does not lower and a
// const struct literal is E601 (ISS-181), so the item stays `var`. The checker
// accepts the form, which is what this area gates. The anonymous struct is
// named S.
// `int i` and `struct { int i; } s` keep their names, so `&s.i` is `(&s.i)`.
// `int a[] = {0}` is a [1]i32 and decays to raw_ptr(a); `int *array[]` is an
// array of ptr i32; `extern void f(void)` is a local no-op fn and
// `void (*f_addr)(void) = &f` a () -> void fn-pointer.
struct S { i: i32 }

var i: i32 = 0;
var a: [1]i32 = [0];
var s: S = S { i: 0 };

var array: [3]ptr i32 = unsafe { [(&i) as ptr i32, raw_ptr(a), ((&s.i)) as ptr i32] };

fn f() -> void {
}

var f_addr: () -> void = f;

fn main() -> i32 {
    return 0;
}
