// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_multattr-2.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; ms_printf/ms_scanf attributes
// c-note: in different declaration positions have no SafeC equivalent
// c-note: and are dropped, leaving plain extern "C" fns
// c-note: (const char *, va_list, const char *, ...). va_list is
// c-note: ptr void; literals bound in named consts, passed via
// c-note: raw_ptr(...) as ptr const c_char. dg-warnings dropped.
extern "C" {
    fn my_vprintf_scanf(fmt: ptr const c_char, ap: ptr void, fmt2: ptr const c_char, ...) -> void;
    fn my_vprintf_scanf2(fmt: ptr const c_char, ap: ptr void, fmt2: ptr const c_char, ...) -> void;
    fn my_vprintf_scanf3(fmt: ptr const c_char, ap: ptr void, fmt2: ptr const c_char, ...) -> void;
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
}
