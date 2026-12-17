// source: refs/8cc/test/testmain.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: This file is the 8cc test driver itself, translated as
// c-note: written: externvar1/2 definitions, booltest1/oldstyle1
// c-note: helpers, print/printfail/ffail/fexpect* and main calling
// c-note: testmain(). testmain() is declared in an extern "C" block
// c-note: (SafeC has no bodiless declarations); testmain.c's own
// c-note: prototype check is unchanged. isatty(fileno(stdout)) colour
// c-note: selection is dropped in favour of the plain branches
// c-note: (<unistd.h>/stdout are not in the c99 table), as is the
// c-note: fflush(stdout) in print. String params are ptr const
// c-note: c_char; %f args are passed as f64.
extern "C" {
    fn testmain() -> void;
    fn exit(status: c_int) -> void;
}
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
var externvar1: i32 = 98;
var externvar2: i32 = 99;
fn booltest1(x: bool) -> i32 {
    return x as i32;
}
fn oldstyle1(x: i32, y: i32) -> i32 {
    return x + y;
}
fn print(s: ptr const c_char) -> void {
    io.printf("Testing %s ... ", s);
}
fn printfail() -> void {
    io.printf("Failed\n");
}
fn ffail(file: ptr const c_char, line: i32, msg: ptr const c_char) -> void {
    printfail();
    io.printf("%s:%d: %s\n", file, line, msg);
    exit(1 as c_int);
}
fn fexpect(file: ptr const c_char, line: i32, a: i32, b: i32) -> void {
    if a == b {
        return;
    }
    printfail();
    io.printf("%s:%d: %d expected, but got %d\n", file, line, a, b);
    exit(1 as c_int);
}
fn fexpect_string(file: ptr const c_char, line: i32, a: ptr const c_char, b: ptr const c_char) -> void {
    if cs.strcmp(a, b) == 0 as c_int {
        return;
    }
    printfail();
    io.printf("%s:%d: \"%s\" expected, but got \"%s\"\n", file, line, a, b);
    exit(1 as c_int);
}
fn fexpectf(file: ptr const c_char, line: i32, a: f32, b: f32) -> void {
    if a == b {
        return;
    }
    printfail();
    io.printf("%s:%d: %f expected, but got %f\n", file, line, a as f64, b as f64);
    exit(1 as c_int);
}
fn fexpectd(file: ptr const c_char, line: i32, a: f64, b: f64) -> void {
    if a == b {
        return;
    }
    printfail();
    io.printf("%s:%d: %lf expected, but got %lf\n", file, line, a, b);
    exit(1 as c_int);
}
fn fexpectl(file: ptr const c_char, line: i32, a: c_long, b: c_long) -> void {
    if a == b {
        return;
    }
    printfail();
    io.printf("%s:%d: %ld expected, but got %ld\n", file, line, a, b);
    exit(1 as c_int);
}
fn main() -> i32 {
    testmain();
    io.printf("OK\n");
    return 0;
}
