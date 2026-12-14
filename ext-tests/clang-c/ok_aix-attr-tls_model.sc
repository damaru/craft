// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/aix-attr-tls_model.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `y` became const
// c-note: expected-no-diagnostics upstream. The file declares the same
// thread-local static `y` four times with different tls_model attributes.
// SafeC has no __thread, no attributes and no redeclaration, so the four
// declarations collapse to one global y. main is added for the run-mode area.
const y: i32 = 0;

fn main() -> i32 {
    return y;
}
