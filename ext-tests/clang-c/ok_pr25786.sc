// source: refs/rust/src/llvm-project/clang/test/Sema/pr25786.c
// tags: sema x86
// review: fixed the c-note's wrong reason for dropping `pf` (E311, not a lowering gap)
// c-note: upstream has two RUNs: with -DTEST it expects 2 warnings
// ('stdcall' calling convention is not supported for this target) on the
// regparm/stdcall function pointer `pf` and function `foo`; without TEST it
// expects no diagnostics on the same declarations. SafeC has no calling-
// convention attributes and no -DTEST branch, so the well-formed ok_ file
// keeps the no-diagnostics shape: `foo` as a plain fn taking i32 and
// returning i32 (its C body is empty, so it returns 0), and the
// regparm/stdcall annotations dropped. `pf` is dropped as well: it is an
// uninitialised `void ()` function-pointer non-definition, and a fn-pointer
// global needs an initialiser here while `null` cannot infer the pointer
// type (E311). main is added for run mode (C has
// none) and returns foo's result minus itself so it exits 0 either way.
fn foo(a: i32) -> i32 { return a - a; }
fn main() -> i32 { return foo(3) - foo(3); }
