// source: refs/c-testsuite/tests/single-exec/00197.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 1234
// run: 4567
// run: 4568
// run: 4569
// run: 4570
// run: 1234
// run: 8901
// run: 2345
// c-note: the static globals fred and joe are top-level var globals, joe
// zero-filled; SafeC has no static local, so henry's static fred becomes
// the top-level var henry_fred, initialised once as the static local is;
// fred++ is fred += 1
var fred: i32 = 1234;
var joe: i32;
var henry_fred: i32 = 4567;
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn henry() -> void { unsafe {
    var r: c_int = printf("%d\n", henry_fred);
    henry_fred += 1;
} }
fn main() -> i32 { unsafe {
    var r1: c_int = printf("%d\n", fred);
    henry();
    henry();
    henry();
    henry();
    var r2: c_int = printf("%d\n", fred);
    fred = 8901;
    joe = 2345;
    var r3: c_int = printf("%d\n", fred);
    var r4: c_int = printf("%d\n", joe);
    return 0;
} }
