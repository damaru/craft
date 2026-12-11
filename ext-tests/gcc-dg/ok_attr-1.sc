// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/attr-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; tests strftime format
// attributes: first_arg_num must be 0. #define DONT_GNU_PROTOTYPE and
// #include "format.h" are hand-resolved (no SafeC preprocessor); the
// __attribute__((__format__(gnu_attr___strftime__, 1, 0))) on foo0 and
// __attribute__((__format__(gnu_attr___strftime__, 1, 2))) on foo1 have
// no SafeC equivalent and are dropped, leaving the plain extern
// declarations as extern "C" fns: foo0 is (ptr const c_char) -> void and
// foo1 is (ptr const c_char, ...) -> void. The dg-error "cannot format"
// on foo1 (strftime first_arg_num != 0) is a GCC attribute diagnostic
// with no SafeC counterpart. Neither fn is called.
extern "C" {
    fn foo0(fmt: ptr const c_char) -> void;
    fn foo1(fmt: ptr const c_char, ...) -> void;
}
