// source: refs/c-testsuite/tests/single-exec/00212.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: Ok
// c-note: the #if defined chain is resolved by hand: this host is LP64, so
// the __LP64__ branch is kept and the __LLP64__, __ILP32__ and #else arms
// are dropped; sizeof takes a type, so sizeof(short) is sizeof(c_short),
// sizeof(int) is sizeof(i32), sizeof(long int) is sizeof(c_long),
// sizeof(long long int) is sizeof(c_longlong) and sizeof(void*) is
// sizeof(ptr void); the (void) casts on printf are dropped as SafeC binds
// the result to a var
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    if (sizeof(c_short) == 2 && sizeof(i32) == 4 && sizeof(c_long) == 8 && sizeof(c_longlong) == 8 && sizeof(ptr void) == 8) {
        var r1: c_int = printf("Ok\n");
    } else {
        var r2: c_int = printf("KO __LP64__\n");
    }
    return 0;
} }