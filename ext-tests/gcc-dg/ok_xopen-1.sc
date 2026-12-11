// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/xopen-1.c
// tags: portable needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wformat; -Wformat warning probes
// c-note: dropped. SafeC has no format checking and no preprocessor,
// c-note: so #include "format.h" is resolved by hand: printf is a
// cinclude builtin via io, scanf/vprintf/vscanf are not in the c99
// c-note: stdio prelude so they are hand externs, va_list is an opaque
// c-note: ptr void, wint_t/wchar_t are c_int (c99-scanf-1.sc spelling),
// c-note: and every format literal is kept verbatim with its C argument
// c-note: list. The checker does not validate format strings against
// c-note: variadic arguments, so the warned-about forms type-check.
use io = cinclude("stdio.h");
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
    fn vprintf(fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vscanf(fmt: ptr const c_char, ap: ptr void) -> c_int;
}
fn foo(i: i32, u: c_uint, lc: c_int, ls: ptr c_int, ip: ptr i32, d: f64, s: ptr c_char, p: ptr void, n: ptr i32, l: c_long, i2: i32, fp: ptr f32, lp: ptr c_long, va: ptr void) -> void {
    io.printf("%C", lc);
    io.printf("%3C", lc);
    io.printf("%.3C", lc);
    io.printf("%hC", lc);
    io.printf("%hhC", lc);
    io.printf("%lC", lc);
    io.printf("%llC", lc);
    io.printf("%jC", lc);
    io.printf("%zC", lc);
    io.printf("%tC", lc);
    io.printf("%LC", lc);
    io.printf("%-C", lc);
    io.printf("%+C", lc);
    io.printf("% C", lc);
    io.printf("%#C", lc);
    io.printf("%0C", lc);
    io.printf("%'C", lc);
    io.printf("%S", ls);
    io.printf("%3S", ls);
    io.printf("%.3S", ls);
    io.printf("%hS", ls);
    io.printf("%hhS", ls);
    io.printf("%lS", ls);
    io.printf("%llS", ls);
    io.printf("%jS", ls);
    io.printf("%zS", ls);
    io.printf("%tS", ls);
    io.printf("%LS", ls);
    io.printf("%-S", ls);
    io.printf("%+S", ls);
    io.printf("% S", ls);
    io.printf("%#S", ls);
    io.printf("%0S", ls);
    io.printf("%'S", ls);
    scanf("%C", ls);
    scanf("%S", ls);
    scanf("%*C%*S");
    scanf("%2C%3S", ls, ls);
    scanf("%hC", ls);
    scanf("%hhC", ls);
    scanf("%lC", ls);
    scanf("%llC", ls);
    scanf("%jC", ls);
    scanf("%zC", ls);
    scanf("%tC", ls);
    scanf("%LC", ls);
    scanf("%hS", ls);
    scanf("%hhS", ls);
    scanf("%lS", ls);
    scanf("%llS", ls);
    scanf("%jS", ls);
    scanf("%zS", ls);
    scanf("%tS", ls);
    scanf("%LS", ls);
    scanf("%aS", fp);
    io.printf("%'d%'i%'u%'f%'F%'g%'G", i, i, u, d, d, d, d);
    io.printf("%'o", u);
    io.printf("%'x", u);
    io.printf("%'X", u);
    io.printf("%'e", d);
    io.printf("%'E", d);
    io.printf("%'a", d);
    io.printf("%'A", d);
    io.printf("%'c", i);
    io.printf("%'s", s);
    io.printf("%'p", p);
    io.printf("%'n", n);
    scanf("%1$d", ip);
    io.printf("%1$d", i);
    io.printf("%1$d", l);
    io.printf("%3$*2$.*1$ld", i2, i, l);
    io.printf("%4$ld%7$ld%5$d%6$d%3$d%1$d%2$d", i, i, i, l, i, i, l);
    scanf("%4$ld%7$ld%5$d%6$d%3$d%1$d%2$d", ip, ip, ip, lp, ip, ip, lp);
    io.printf("%1$d%d", i, i);
    io.printf("%%%1$d%%%2$d", i, i);
    io.printf("%d%2$d", i);
    io.printf("%1$*d", i, i);
    io.printf("%*1$d", i);
    scanf("%1$d%d", ip, ip);
    scanf("%*f%%%1$d%%%2$d", ip, ip);
    io.printf("%2$d", i);
    io.printf("%0$d", i);
    io.printf("%3$d%1$d", i, i, i);
    io.printf("%2$d%1$d", i, i, i);
    vprintf("%3$d%1$d", va);
    scanf("%3$d%1$d", ip, ip, ip);
    scanf("%3$d%1$d", ip, ip, ip, i);
    scanf("%3$d%1$d", ip, i, ip);
    vscanf("%3$d%1$d", va);
    scanf("%2$*d%1$d", ip, ip);
    io.printf("%1$d%1$d", i);
    scanf("%1$d%1$d", ip);
}
