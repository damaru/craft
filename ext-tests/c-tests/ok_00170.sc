// source: refs/c-testsuite/tests/single-exec/00170.c
// tags: portable c89 needs-libc needs-cpp
// review: fixed frod held as i32 so the C int-to-enum assignment prints 12
// run: 0 1 2 3 54 73 74 75
// run: 12
// run: 54
// run: enum to int: 1
// c-note: the forward enum efoo and the forward use in Sforward_use are
// resolved by defining efoo first; it_real_fn is defined before
// should_compile assigns it, since SafeC has no forward function
// declarations; should_compile writes through s, so its parameter is a
// var; SafeC has no unchecked int-to-enum conversion, so frod is held as an
// i32 to keep C's int-valued enum assignment (12) and print 12; &epos is
// cast to ptr c_uint for deref_uintptr
enum fred { a, b, c, d, e = 54, f = 73, g, h }
enum efoo { ONE, TWO }
enum Epositive { epos_one, epos_two }
struct Sforward_use { fmember: (efoo) -> i32 }
struct S2 { f2: () -> efoo }
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn it_real_fn() -> efoo {
    return efoo.TWO;
}
fn should_compile(var s: ptr S2) -> void { unsafe {
    (*s).f2 = it_real_fn;
} }
fn deref_uintptr(p: ptr c_uint) -> c_uint { unsafe {
    return *p;
} }
fn main() -> i32 { unsafe {
    var frod: i32 = fred.a as i32;
    var epos: Epositive = Epositive.epos_two;
    var r1: c_int = printf("%d %d %d %d %d %d %d %d\n", fred.a as i32, fred.b as i32, fred.c as i32, fred.d as i32, fred.e as i32, fred.f as i32, fred.g as i32, fred.h as i32);
    frod = 12;
    var r2: c_int = printf("%d\n", frod);
    frod = fred.e as i32;
    var r3: c_int = printf("%d\n", frod);
    var r4: c_int = printf("enum to int: %u\n", deref_uintptr((&epos) as ptr c_uint));
    return 0;
} }
