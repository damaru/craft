// source: refs/rust/src/llvm-project/clang/test/Sema/weak-import-on-enum.c
// tags: sema
// review: ok
// c-note: upstream expects no diagnostics for attributes on an enum. SafeC
// has no attributes, deprecated or weak_import, so both are dropped and the
// enum stands as an ordinary declaration. main is added (the C test has
// none).
enum A {
    a0,
}

fn main() -> i32 {
    return 0;
}
