// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/paste2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do run (-std=c99 -pedantic-errors); every ##/stringize
// c-note: paste is resolved by hand and the pasted result written out
// c-note: directly: fifty = 50, m3/__muldi3 (= NDW() -> m3 = 50 and
// c-note: __muldi3) are sequence statements, five0 = xglue(glue(fi,ve),0),
// c-note: five0 != 50 (glue3(fi,ve0 !,= glue(5,0))), 50 >> 1 != 25
// c-note: (glue_var), glue(12) != 12, the placemarker block (int a=1,
// c-note: int ab=1, each ++, so a==3 and ab==3), EMPTY1/TEMPTY, the wide
// c-note: literals L"wide string"/L'w' (wchar_t is c_int; L'w' becomes
// c-note: 119 and the wide string an ordinary str, as in ok_lexstrng.sc),
// c-note: hh = "%:%:" (xstr(xglue(glue(%,:), glue(%,:))) stringizes to
// c-note: %:%:, bound in a named const for raw_ptr; strcmp takes ptr),
// c-note: the digraph array <:1:> = <% 1 %>, the compound assignments
// c-note: x >>= 1, x <<= 1, x *= 2, x += 100, x -= 50, x /= 2, x %= 20,
// c-note: x &= 254, x |= 16, x ^= 18 (x ends 10), the operator chain
// c-note: 0 >= 1 || 1 <= 0, .1 != .1, and 1.0e+1 != 10.0 (left-to-right
// c-note: glue3). #if DEBUG resolves by hand (undefined: puts is empty,
// c-note: so err only aborts); __WCHAR_TYPE__ int branch taken. The C
// c-note: function named glue returns its argument (written gluefn here
// c-note: to avoid clashing with the pasted identifiers).
extern "C" {
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn abort() -> void;
}
const hh: str = "%:%:";
const wstr: str = "wide string";
fn gluefn(x: i32) -> i32 {
    return x;
}
fn main() -> i32 {
    var fifty: i32 = 50;
    var m3: i32 = 50;
    var muldi3: i32 = 50;
    var five0: i32 = 50;
    if (five0 != 50) {
        abort();
    }
    if (50 >> 1 != 25) {
        abort();
    }
    if (gluefn(12) != 12) {
        abort();
    }
    var a: i32 = 1;
    var ab: i32 = 1;
    a += 1;
    a += 1;
    ab += 1;
    ab += 1;
    if (a != 3 || ab != 3) {
        abort();
    }
    var e1: i32 = 123;
    var te: i32 = 123;
    if (e1 != 123 || te != 123) {
        abort();
    }
    var wc_array: str = wstr;
    var wc: c_int = 119;
    var array: [1]i32 = [1];
    var x: i32 = 4;
    if (array[0] != 1) {
        abort();
    }
    x >>= 1;
    x <<= 1;
    x *= 2;
    x += 100;
    x -= 50;
    x /= 2;
    x %= 20;
    x &= 254;
    x |= 16;
    x ^= 18;
    if (x != 10 || 0 >= 1 || 1 <= 0) {
        abort();
    }
    if (strcmp(raw_ptr(hh) as ptr const c_char, raw_ptr(hh) as ptr const c_char) != 0) {
        abort();
    }
    if (0.1 != 0.1) {
        abort();
    }
    if (1.0e+1 != 10.0) {
        abort();
    }
    return 0;
}
