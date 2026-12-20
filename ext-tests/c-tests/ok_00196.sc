// source: refs/c-testsuite/tests/single-exec/00196.c
// tags: portable c89 needs-libc needs-cpp
// review: fixed fred/joe printed the "%d" format supplied by the caller instead of their names
// run: fred
// run: 0
// run: fred
// run: joe
// run: 1
// run: joe
// run: fred
// run: 0
// run: joe
// run: 1
// run: fred
// run: 0
// run: fred
// run: joe
// run: 1
// run: joe
// run: fred
// run: 0
// run: joe
// run: 1
// c-note: the int conditions of && and || are written != 0 and the bool
// results are cast with as; && and || short-circuit as in C, so the called
// functions and their output match the C test
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn fred() -> i32 { unsafe {
    var r: c_int = printf("fred\n");
    return 0;
} }
fn joe() -> i32 { unsafe {
    var r: c_int = printf("joe\n");
    return 1;
} }
fn main() -> i32 { unsafe {
    var r1: c_int = printf("%d\n", ((fred() != 0) && (joe() != 0)) as i32);
    var r2: c_int = printf("%d\n", ((fred() != 0) || (joe() != 0)) as i32);
    var r3: c_int = printf("%d\n", ((joe() != 0) && (fred() != 0)) as i32);
    var r4: c_int = printf("%d\n", ((joe() != 0) || (fred() != 0)) as i32);
    var r5: c_int = printf("%d\n", ((fred() != 0) && ((1 + joe()) != 0)) as i32);
    var r6: c_int = printf("%d\n", ((fred() != 0) || ((0 + joe()) != 0)) as i32);
    var r7: c_int = printf("%d\n", ((joe() != 0) && ((0 + fred()) != 0)) as i32);
    var r8: c_int = printf("%d\n", ((joe() != 0) || ((1 + fred()) != 0)) as i32);
    return 0;
} }
