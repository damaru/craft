// expect: E116 line 7 col 1
// q: Q52
// A top-level `const` always needs an initializer (language.md §6.1), so it
// is E116 here rather than a Zeroable E301; the top-level zero-init site is
// a `var` (err_e301_global_var.sc).
struct N { p: own(i32) }
const g: N;

fn f() -> void { }
