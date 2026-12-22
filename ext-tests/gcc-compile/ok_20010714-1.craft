// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010714-1.c
// tags: portable c89 gcc-ext
// c-note: the noreturn and format attributes are dropped; the three
// c-note: declarations become extern "C" declarations (d1 variadic).
extern "C" {
    fn d0() -> void;
    fn d1(s: ptr const c_char, ...) -> void;
    fn d2() -> void;
}
