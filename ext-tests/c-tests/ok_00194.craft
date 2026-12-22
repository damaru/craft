// source: refs/c-testsuite/tests/single-exec/00194.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 0
// c-note: printf("%d", a++) prints the old a and then steps it, so the
// store and the step are separate statements; the break makes the rest of
// the body unreachable, as in C, and the statements after it are kept;
// b is uninitialised in C and zero-filled here; the char comparisons and
// the b++ step cast through c_char
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var a: i32 = 0;
    var b: c_char = 0;
    while (a < 2) {
        var r1: c_int = printf("%d", a);
        a += 1;
        break;
        b = 'A' as c_char;
        while (b < 'C' as c_char) {
            var r2: c_int = printf("%c", b);
            b = (b + 1) as c_char;
        }
        var r3: c_int = printf("e");
    }
    var r4: c_int = printf("\n");
    return 0;
} }
