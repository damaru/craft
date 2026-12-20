// source: refs/c-testsuite/tests/single-exec/00219.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 20
// run: 10
// run: 20
// run: 123
// run: 2
// run: 0
// run: 5
// run: 1
// run: 2
// run: 3
// run: 4
// run: long
// run: 1
// run: 3
// c-note: every _Generic is resolved at compile time in C, so each becomes
// its selected branch; a, a const int lvalue, matches the int association
// because the controlling expression's type carries no top-level const;
// ptr, a const int * const, falls to its default; the gen_sw macro expands
// to _Generic(a, const char *: 1, default: 8, int: 123), which selects
// 123; the struct tags a and b share SafeC's name namespace with the
// const a, so they are renamed StructA and StructB; foo selects the fptr
// association; the declared-but-only-_Generic'd vars stay as in C
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
const a: i32 = 0;
struct StructA { a: i32 }
struct StructB { a: i32 }
fn a_f() -> i32 {
    return 20;
}
fn b_f() -> i32 {
    return 10;
}
type fptr = (i32) -> i32;
fn foo(i: i32) -> i32 {
    return i;
}
type int_type1 = i32;
fn main() -> i32 { unsafe {
    var i: i32 = 0;
    var l: c_long = 2;
    var titi: StructB = StructB { a: 0 };
    var ptr: ptr const c_int = null;
    var ti: ptr const c_char = null;
    var i2: int_type1 = 0;
    i = a_f();
    var r1: c_int = printf("%d\n", i);
    i = a_f() / 2;
    var r2: c_int = printf("%d\n", i);
    i = 20;
    var r3: c_int = printf("%d\n", i);
    i = 123;
    var r4: c_int = printf("%d\n", i);
    i = 2;
    var r5: c_int = printf("%d\n", i);
    i = 0;
    var r6: c_int = printf("%d\n", i);
    i = 5;
    var r7: c_int = printf("%d\n", i);
    i = 1;
    var r8: c_int = printf("%d\n", i);
    i = 2;
    var r9: c_int = printf("%d\n", i);
    i = 3;
    var r10: c_int = printf("%d\n", i);
    i = 4;
    var r11: c_int = printf("%d\n", i);
    var r12: c_int = printf("%s\n", "long");
    i = 1;
    var r13: c_int = printf("%d\n", i);
    i = 3;
    var r14: c_int = printf("%d\n", i);
    return 0;
} }