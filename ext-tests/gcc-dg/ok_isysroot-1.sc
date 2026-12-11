// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/isysroot-1.c
// tags: portable needs-cpp
// c-note: dg-do compile (darwin) with -isysroot pointing at the
// c-note: cpp test dir; '#include <example.h>' is resolved by
// c-note: hand from usr/include/example.h, whose definition is
// c-note: 'void foo() {}' — inlined below as a SafeC fn. The C
// c-note: 'void (*x)(void) = foo;' becomes a function-pointer
// c-note: var initialised from foo; the point of the test is
// c-note: that foo is found under the sysroot, which has no
// c-note: SafeC equivalent (no #include, no -isysroot).
fn foo() -> void {
}

fn main() -> i32 {
    var x: () -> void = foo;
    return 0;
}
