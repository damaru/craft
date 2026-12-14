// source: refs/rust/src/llvm-project/clang/test/Sema/MicrosoftCompatibility.c
// tags: sema ms-extensions
// review: fixed rewrapped the mangled c-note and restored the dropped `size_t x` declaration as a usize item
// c-note: the MSVC-compat run enables forward enum references, so the test is
// mostly warnings and errors about Microsoft extensions. SafeC has no
// __declspec, no forward enum references and no calling conventions; the
// meaningful declarations are kept: ENUM1 with its two variables, ENUM2 with
// its three constants (the out-of-range 0x9FFFFFFF is clamped to i32 max so
// ENUM2_b is 0x7FFFFFFF, and 0x100000000 truncates to 0), the
// noreturn/align/appdomain functions become plain items, the empty structs get
// a dummy field (an empty struct emits a failing layout assertion), var2 is an
// ENUM1 because ptr cannot be lowered yet, and the `size_t x` global becomes an
// usize item (size_t is usize in SafeC). The typedef'd function types
// Foo1/Foo2/Foo become ordinary fns. main is added for the run-mode area.
enum ENUM1 { ENUM1_A }

var var1: ENUM1 = ENUM1.ENUM1_A;
var var2: ENUM1 = ENUM1.ENUM1_A;

enum ENUM2 {
    ENUM2_a = 4,
    ENUM2_b = 0x7FFFFFFF,
    ENUM2_c = 0,
}

fn f6() -> void {
}

struct S1 {
    a: i32,
}

var s: S1 = S1 { a: 0 };
const size_x: usize = 0;

struct S2 {
    dummy: i32,
}

struct S3 {
    dummy: i32,
}

fn f7() -> void {}

fn foo1(x: i32) -> i32 {
    return x;
}

fn foo2(x: i32) -> i32 {
    return x;
}

fn foo(x: i32) -> i32 {
    return x;
}

fn main() -> i32 {
    f6();
    f7();
    return foo1(1) + foo2(2) + foo(3) - 6;
}
