// source: refs/c-testsuite/tests/single-exec/00206.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: abort = 111
// run: abort = 222
// run: abort = 333
// run: abort = 222
// run: abort = 111
// c-note: the push_macro/pop_macro pragmas and the #define/#undef dance
// are resolved by hand: each printf prints the string the abort macro
// holds at that point; the foobar1/foobar2 defines of the pragma names
// never affect anything
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var r1: c_int = printf("abort = %s\n", "111");
    var r2: c_int = printf("abort = %s\n", "222");
    var r3: c_int = printf("abort = %s\n", "333");
    var r4: c_int = printf("abort = %s\n", "222");
    var r5: c_int = printf("abort = %s\n", "111");
    return 0;
} }