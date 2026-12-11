// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/strify3.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run; xstr(glibc_hack(foo, bar)) must stringify to
// c-note: "foo@bar" with no bogus space before bar; main aborts via
// c-note: err() unless strcmp(a, "foo@bar")==0. SafeC has no
// c-note: preprocessor, so #if DEBUG (undefined -> puts empty macro)
// c-note: and str/xstr/glibc_hack are hand-resolved: a is the literal
// c-note: "foo@bar" bound as named const str, err() becomes abort()
// c-note: alone (puts macro is empty), strcmp/abort are extern "C"
// c-note: fns spelled as in ok_19990407-1.sc, char a[] keeps its
// c-note: array-of-char sense as a str const, main(argc,argv) kept.
extern "C" {
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn abort() -> void;
}
const a: str = "foo@bar";
const exp_s: str = "foo@bar";
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    if (strcmp(raw_ptr(a) as ptr const c_char, raw_ptr(exp_s) as ptr const c_char) != 0) {
        abort();
    }
    return 0;
}
