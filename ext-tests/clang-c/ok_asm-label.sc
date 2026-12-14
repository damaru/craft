// source: refs/rust/src/llvm-project/clang/test/Sema/asm-label.c
// tags: sema
// review: fixed E401 migration: 2 read-only globals `y`, `z` became const; 1 access wrapped in the statement form `unsafe { ... }`; var global `x` kept mutable
// c-note: upstream verifies __asm__ labels on declarations: an asm label may
// be added at first declaration (f -> "fish", h -> "hose") but a conflicting
// or late one is an expected-error (g after first use, second h, late y,
// second z), while x keeps its first spelling and the readlink pair
// (__real_readlink/__asm("readlink") and readlink/__asm("__protected_readlink")
// with readlink calling __real_readlink) is diagnostic-free. SafeC has no asm
// labels and no symbol renaming, so every __asm__(...) specifier is dropped
// and each declarator keeps its name; the conflicting/late declarations are
// collapsed to the single well-formed definition (ok_ must check clean) with
// the intended first-learned label recorded here: f="fish", g=(none, defined
// plainly), h="hose", x="xenon", y=(none), z="zebra". `test` is reserved in
// SafeC (E114), so the C function test is test_y here and returns y, now an
// item-level i32 zero-initialised (C uninitialised global, zero-initialised
// in SafeC). main is added for the run-mode area (the C test has none) and
// calls f, g, readlink and test_y.
var x: i32 = 0;
const y: i32 = 0;
const z: i32 = 0;

fn f() -> void {
    g();
}

fn g() -> void {
}

fn h() -> void {
}

fn test_y() -> i32 {
    return y;
}

fn __real_readlink() -> void {
}

fn readlink() -> void {
    __real_readlink();
}

fn main() -> i32 {
    f();
    g();
    h();
    readlink();
    if (test_y() != 0) {
        return 1;
    }
    unsafe { x += z; }
    return 0;
}
