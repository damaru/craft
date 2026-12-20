// source: refs/c-testsuite/tests/single-exec/00193.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 1
// run: 2
// run: out
// run: 3
// c-note: the switch is a match; case 1 and case 3 return from the arm,
// case 2 falls through to the shared printf("out") tail, which the match
// runs after the arm because there is no fall-through; the empty default
// arm keeps the match exhaustive
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn fred(x: i32) -> void { unsafe {
    match (x) {
        1 => {
            var r1: c_int = printf("1\n");
            return;
        }
        2 => {
            var r2: c_int = printf("2\n");
        }
        3 => {
            var r3: c_int = printf("3\n");
            return;
        }
        default => { }
    }
    var r4: c_int = printf("out\n");
} }
fn main() -> i32 {
    fred(1);
    fred(2);
    fred(3);
    return 0;
}
