// source: refs/tinycc/tests/tests2/17_enum.c
// tags: portable c89 needs-libc
// run: 0 1 2 3 54 73 74 75
// run: 12
// run: 54
// run: enum to int: 1
// c-note: the forward enum declaration is dropped and efoo is
// c-note: defined before its uses (TI-16); it_real_fn is defined
// c-note: before should_compile for the same reason. frod is kept
// c-note: as i32 because C assigns the arbitrary int 12 to it.
use io = cinclude("stdio.h");
enum fred { a = 0, b = 1, c = 2, d = 3, e = 54, f = 73, g = 74, h = 75 }
enum efoo { ONE = 0, TWO = 1 }
enum Epositive { epos_one = 0, epos_two = 1 }
struct Sforward_use { fmember: (efoo) -> i32 }
struct S2 { f2: () -> efoo }
fn it_real_fn() -> efoo {
    return efoo.TWO;
}
fn should_compile(s: ptr S2) -> void {
    unsafe {
        (*s).f2 = it_real_fn;
    }
}
fn deref_uintptr(p: ptr c_uint) -> c_uint {
    unsafe {
        return *p;
    }
}
fn main() -> i32 {
    var frod: i32 = 0;
    var epos: Epositive = Epositive.epos_two;
    io.printf("%d %d %d %d %d %d %d %d\n", fred.a as i32, fred.b as i32, fred.c as i32, fred.d as i32, fred.e as i32, fred.f as i32, fred.g as i32, fred.h as i32);
    frod = 12;
    io.printf("%d\n", frod);
    frod = fred.e as i32;
    io.printf("%d\n", frod);
    unsafe {
        io.printf("enum to int: %u\n", deref_uintptr((&epos) as ptr c_uint));
    }
    return 0;
}
