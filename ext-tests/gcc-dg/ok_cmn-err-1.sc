// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/cmn-err-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat (target solaris2); #include "format.h"
// c-note: resolved by hand (only llong is used, from format.h's
// c-note: "long long int" kludge -> c_longlong) and the
// c-note: __attribute__((format(cmn_err,2,3))) declaration is dropped
// c-note: (SafeC has no format checking, so the warned-about forms
// c-note: type-check as written). cmn_err_func is a hand-written variadic
// c-note: extern "C" fn; long is c_long. const char *string is str.
// c-note: The "\01Foo" literal is kept verbatim.
extern "C" {
    fn cmn_err_func(level: c_int, fmt: ptr const c_char, ...) -> void;
}
const string: str = "foo";
const f1: str = "%s";
const f2: str = "%d %D %o %O %x %X %u";
const f3: str = "%ld %lD %lo %lO %lx %lX %lu";
const f4: str = "%lld %llD %llo %llO %llx %llX %llu";
const f5: str = "%b %s";
const f6: str = "%p";
const f7: str = "%16b";
const f8: str = "%i";
const f9: str = "%d";
const f10: str = "%b";
const foo1: str = "\x01Foo";
fn main() -> i32 {
    var i: c_int = 1;
    var l: c_long = 2;
    var ll: c_longlong = 3;
    cmn_err_func(0, raw_ptr(f1) as ptr const c_char, raw_ptr(string) as ptr const c_char);
    cmn_err_func(0, raw_ptr(f2) as ptr const c_char, i, i, i, i, i, i, i);
    cmn_err_func(0, raw_ptr(f3) as ptr const c_char, l, l, l, l, l, l, l);
    cmn_err_func(0, raw_ptr(f4) as ptr const c_char, ll, ll, ll, ll, ll, ll, ll);
    cmn_err_func(0, raw_ptr(f5) as ptr const c_char, i, raw_ptr(foo1) as ptr const c_char, raw_ptr(string) as ptr const c_char);
    cmn_err_func(0, raw_ptr(f6) as ptr const c_char, raw_ptr(string) as ptr const c_char);
    cmn_err_func(0, raw_ptr(f7) as ptr const c_char, i, raw_ptr(foo1) as ptr const c_char);
    cmn_err_func(0, raw_ptr(f8) as ptr const c_char, i);
    cmn_err_func(0, raw_ptr(f9) as ptr const c_char, l);
    cmn_err_func(0, raw_ptr(f10) as ptr const c_char);
    cmn_err_func(0, raw_ptr(f10) as ptr const c_char, i);
    cmn_err_func(0, raw_ptr(f10) as ptr const c_char, i, i);
    cmn_err_func(0, raw_ptr(f10) as ptr const c_char, raw_ptr(string) as ptr const c_char, i);
    cmn_err_func(0, raw_ptr(f6) as ptr const c_char, 3);
    return 0;
}
