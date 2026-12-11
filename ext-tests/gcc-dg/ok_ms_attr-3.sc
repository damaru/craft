// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_attr-3.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; tests bad uses of the
// c-note: format/format_arg attributes with the ms_printf format
// c-note: type: wrong argument counts, attributes on struct/union/
// c-note: enum types, non-identifier or unknown format types,
// c-note: non-constant numbers, bad number order, non-string format
// c-note: parameters and non-string returns. #define
// c-note: USE_SYSTEM_FORMATS and #include "format.h" are hand-
// c-note: resolved (no SafeC preprocessor); all __attribute__((...))
// c-note: have no SafeC equivalent and are dropped, leaving plain
// c-note: extern "C" declarations with the C parameter types spelled
// c-note: in SafeC (char*/signed char*/unsigned char* become ptr
// c_char/ptr c_schar/ptr c_uchar; empty () becomes () -> void;
// c-note: format_arg functions keep their declared return types).
// c-note: The struct s0/s1, union u0/u1 and enum e0/e1 types keep
// c-note: their dg-error shape as plain SafeC aggregate items. The
// c-note: (long long)(10/5) and (3-2) attribute arguments and the
// c-note: extern int foo; declaration vanish with the attributes,
// c-note: except foo itself which stays as an item-level var. All
// c-note: dg-error/dg-warning attribute diagnostics drop.
extern "C" {
    fn fa0(fmt: ptr const c_char, ...) -> void;
    fn fa1(fmt: ptr c_char, ...) -> void;
    fn fa2(s: ptr const c_char) -> ptr c_char;
    fn fa3(s: ptr c_char) -> ptr c_char;
    fn fb0(fmt: ptr const c_char, ...) -> void;
    fn fb1(fmt: ptr const c_char, ...) -> void;
    fn fb2(fmt: ptr const c_char, ...) -> void;
    fn fb3(fmt: ptr const c_char, ...) -> void;
    fn fb4(fmt: ptr const c_char, ...) -> void;
    fn fc1(s: ptr const c_char) -> void;
    fn fc2(s: ptr const c_char) -> void;
    fn fc3(s: ptr const c_char) -> void;
    fn fe0(fmt: ptr const c_char, ...) -> void;
    fn fe1(fmt: ptr const c_char, ...) -> void;
    fn ff0(fmt: ptr const c_char, ...) -> void;
    fn ff1(fmt: ptr const c_char, ...) -> void;
    fn ff2(fmt: ptr const c_char, ...) -> void;
    fn ff3(s: ptr const c_char) -> ptr c_char;
    fn ff4(s: ptr const c_char) -> ptr c_char;
    fn fg0() -> void;
    fn fg1() -> void;
    fn fg2() -> void;
    fn fg3() -> void;
    fn fh0(n: i32, ...) -> void;
    fn fh1(s: ptr c_schar, ...) -> void;
    fn fh2(s: ptr c_uchar, ...) -> void;
    fn fh3(fmt: ptr const c_char, ...) -> void;
    fn fh4(fmt: ptr const c_char, n: i32, ...) -> void;
    fn fi0(n: i32) -> ptr c_char;
    fn fi1(s: ptr c_schar) -> ptr c_char;
    fn fi2(s: ptr c_uchar) -> ptr c_char;
    fn fi3(s: ptr const c_char) -> i32;
    fn fi4(s: ptr const c_char) -> ptr c_schar;
    fn fi5(s: ptr const c_char) -> ptr c_uchar;
}
struct s0 { i: i32 }
union u0 { i: i32 }
enum e0 { E0V0 }
struct s1 { i: i32 }
union u1 { i: i32 }
enum e1 { E1V0 }
var foo: i32 = 0;
