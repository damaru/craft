// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_multattr-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; multiple ms_printf/ms_scanf
// c-note: format attributes on one declaration / repeated declarations
// c-note: have no SafeC equivalent and are dropped, leaving plain
// c-note: extern "C" fns (const char *, va_list, const char *, ...).
// c-note: va_list is ptr void; string literals are bound in named
// c-note: consts and passed via raw_ptr(...) as ptr const c_char.
// c-note: The dg-warning expectations have no SafeC counterpart.
extern "C" {
    fn my_vprintf_scanf(fmt: ptr const c_char, ap: ptr void, fmt2: ptr const c_char, ...) -> void;
    fn my_vprintf_scanf2(fmt: ptr const c_char, ap: ptr void, fmt2: ptr const c_char, ...) -> void;
    fn my_vprintf_scanf3(fmt: ptr const c_char, ap: ptr void, fmt2: ptr const c_char, ...) -> void;
    fn my_vprintf_scanf4(fmt: ptr const c_char, ap: ptr void, fmt2: ptr const c_char, ...) -> void;
}

const FMT_D: str = "%d";
const FMT_LD: str = "%ld";
const FMT_PCT: str = "%";

fn foo(ap: ptr void, ip: ptr i32, lp: ptr c_long) -> void {
    my_vprintf_scanf(raw_ptr(FMT_D) as ptr const c_char, ap, raw_ptr(FMT_D) as ptr const c_char, ip);
    my_vprintf_scanf(raw_ptr(FMT_D) as ptr const c_char, ap, raw_ptr(FMT_LD) as ptr const c_char, lp);
    my_vprintf_scanf(raw_ptr(FMT_PCT) as ptr const c_char, ap, raw_ptr(FMT_D) as ptr const c_char, ip);
    my_vprintf_scanf(raw_ptr(FMT_D) as ptr const c_char, ap, raw_ptr(FMT_LD) as ptr const c_char, ip);
    my_vprintf_scanf2(raw_ptr(FMT_D) as ptr const c_char, ap, raw_ptr(FMT_D) as ptr const c_char, ip);
    my_vprintf_scanf2(raw_ptr(FMT_D) as ptr const c_char, ap, raw_ptr(FMT_LD) as ptr const c_char, lp);
    my_vprintf_scanf2(raw_ptr(FMT_PCT) as ptr const c_char, ap, raw_ptr(FMT_D) as ptr const c_char, ip);
    my_vprintf_scanf2(raw_ptr(FMT_D) as ptr const c_char, ap, raw_ptr(FMT_LD) as ptr const c_char, ip);
    my_vprintf_scanf3(raw_ptr(FMT_D) as ptr const c_char, ap, raw_ptr(FMT_D) as ptr const c_char, ip);
    my_vprintf_scanf3(raw_ptr(FMT_D) as ptr const c_char, ap, raw_ptr(FMT_LD) as ptr const c_char, lp);
    my_vprintf_scanf3(raw_ptr(FMT_PCT) as ptr const c_char, ap, raw_ptr(FMT_D) as ptr const c_char, ip);
    my_vprintf_scanf3(raw_ptr(FMT_D) as ptr const c_char, ap, raw_ptr(FMT_LD) as ptr const c_char, ip);
    my_vprintf_scanf4(raw_ptr(FMT_D) as ptr const c_char, ap, raw_ptr(FMT_D) as ptr const c_char, ip);
    my_vprintf_scanf4(raw_ptr(FMT_D) as ptr const c_char, ap, raw_ptr(FMT_LD) as ptr const c_char, lp);
    my_vprintf_scanf4(raw_ptr(FMT_PCT) as ptr const c_char, ap, raw_ptr(FMT_D) as ptr const c_char, ip);
    my_vprintf_scanf4(raw_ptr(FMT_D) as ptr const c_char, ap, raw_ptr(FMT_LD) as ptr const c_char, ip);
}
