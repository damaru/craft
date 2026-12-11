// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_attr-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; tests strftime format
// c-note: attributes: first_arg_num must be 0. #define
// c-note: DONT_GNU_PROTOTYPE and #include "format.h" are hand-
// c-note: resolved (no SafeC preprocessor); the
// c-note: __attribute__((__format__(__ms_strftime__, 1, 0))) on foo0
// c-note: and __attribute__((__format__(__ms_strftime__, 1, 2))) on
// c-note: foo1 have no SafeC equivalent and are dropped, leaving
// c-note: the plain extern declarations as extern "C" fns: foo0 is
// c-note: (ptr const c_char) -> void and foo1 is (ptr const c_char,
// c-note: ...) -> void. The dg-error "cannot format" on foo1 has no
// c-note: SafeC counterpart. Neither fn is called.
extern "C" {
    fn foo0(fmt: ptr const c_char) -> void;
    fn foo1(fmt: ptr const c_char, ...) -> void;
}
