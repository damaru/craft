// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/isysroot-2.c
// tags: portable needs-cpp
// c-note: dg-do compile (darwin) with -isysroot pointing at the
// c-note: cpp test dir; '#include <Carbon/Carbon.h>' is resolved
// c-note: by hand from System/Library/Frameworks/
// c-note: Carbon.framework/Headers/Carbon.h, whose definition
// c-note: is 'void foo() {}' — inlined below as a SafeC fn. The
// c-note: C 'void (*x)(void) = foo;' becomes a function-pointer
// c-note: var initialised from foo. The isysroot search itself
// c-note: has no SafeC equivalent (no #include, no -isysroot).
fn foo() -> void {
}

fn main() -> i32 {
    var x: () -> void = foo;
    return 0;
}
