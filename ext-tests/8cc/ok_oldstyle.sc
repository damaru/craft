// source: refs/8cc/test/oldstyle.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. K&R definitions are normalised to typed SafeC
// c-note: signatures (implicit int becomes i32, oldstyle4's double
// c-note: parameter and int return are spelled out, its result cast
// c-note: back to i32). oldstyle1 is defined in testmain.c and inlined
// c-note: here; no_declaration is defined before its use (SafeC has no
// c-note: forward declarations). The __8cc__ pragma is dropped.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn oldstyle1(x: i32, y: i32) -> i32 {
    return x + y;
}
fn oldstyle2() -> i32 {
    return 4;
}
fn oldstyle3(a: i32) -> i32 {
    return a;
}
fn oldstyle4(a: i32, b: f64) -> i32 {
    return ((a as f64) + b) as i32;
}
fn no_declaration() -> i32 {
    return 3;
}
fn testmain() -> void {
    io.printf("Testing K&R ... ");;
    if (((no_declaration()) as i32) != ((3) as i32)) { abort(); };
    if (((oldstyle1(3, 4)) as i32) != ((7) as i32)) { abort(); };
    if (((oldstyle2()) as i32) != ((4) as i32)) { abort(); };
    if (((oldstyle3(5)) as i32) != ((5) as i32)) { abort(); };
    if (((oldstyle4(5, 4.0)) as i32) != ((9) as i32)) { abort(); };
}
