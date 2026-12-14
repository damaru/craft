// source: refs/rust/src/llvm-project/clang/test/Sema/attr-unknown.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `x` became const
// c-note: upstream is -verify expecting unknown-attribute warnings for
// foobar on x and bogusattr on z. SafeC has no __attribute__ syntax, so
// both declarations are kept plain and well formed (z gets a stub body)
// and the warnings are dropped. main is added for run mode; the C test
// has none (-fsyntax-only).
const x: i32 = 0;

fn z() -> void { }

fn main() -> i32 {
    z();
    return x;
}
