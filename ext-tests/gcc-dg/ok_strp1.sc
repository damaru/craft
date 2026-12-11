// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/strp1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run; regression for stringizing + token pasting:
// c-note: S(I.1) with I=1 gives s1="1.1" (= t1), and S(f(1)(2)) with
// c-note: f->h, h(a)=a+f gives s2="1+h(2)" (= t2); main aborts unless
// c-note: strcmp(s1,t1)==0 and strcmp(s2,t2)==0. SafeC has no
// c-note: preprocessor, so S/_S/h/f/I and #undef are hand-resolved:
// c-note: the four file-scope char arrays become item-level const
// c-note: str values with those literals, and strcmp/abort keep C
// c-note: shapes as extern "C" fns with str passed as
// c-note: raw_ptr(s) as ptr const c_char.
extern "C" {
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn abort() -> void;
}
const s1: str = "1.1";
const t1: str = "1.1";
const s2: str = "1+h(2)";
const t2: str = "1+h(2)";
fn main() -> i32 {
    if (strcmp(raw_ptr(s1) as ptr const c_char, raw_ptr(t1) as ptr const c_char) != 0) {
        abort();
    }
    if (strcmp(raw_ptr(s2) as ptr const c_char, raw_ptr(t2) as ptr const c_char) != 0) {
        abort();
    }
    return 0;
}
