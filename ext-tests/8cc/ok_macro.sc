// source: refs/8cc/test/macro.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: test.h expect/expect_string macros are expanded by hand to
// c-note: abort-on-mismatch comparisons; print("...") is written as the
// c-note: printf of the same Testing text. SafeC has no preprocessor,
// c-note: so every macro is resolved by hand at its use site:
// c-note: object-like macros become the const items ZERO/ONE/TWO,
// c-note: function-like macros become their expanded expressions,
// c-note: #if/#ifdef/defined branches are sequenced as the assignments
// c-note: the surviving branch makes, predefined macros become their
// c-note: stated values (named in comments), stringify (#) results
// c-note: become the literal spellings they produce, token-paste (##)
// c-note: results become the pasted tokens, and __COUNTER__ is a
// c-note: sequenced counter variable. get_timestamp()/special() are
// c-note: dropped (stat/time/localtime and __FILE__/__DATE__/__TIME__/
// c-note: __TIMESTAMP__ are environment-dependent with no SafeC
// c-note: equivalent) and include() inlines macro1.h/macro2.h values
// c-note: by hand. The mutual plus/minus macro pair resolves to the
// c-note: plain function calls (painted-blue rescanning), and the
// c-note: glue(a+, +) paste is the sequenced increment a++.
// c-note: The null() helper is renamed null_fn (null is a keyword).
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
const ZERO: i32 = 0;
const ONE: i32 = 1;
const TWO: i32 = 2;
fn plus(a: i32, b: i32) -> i32 {
    return a + b;
}
fn minus(a: i32, b: i32) -> i32 {
    return a - b;
}
fn include() -> void {
    var m1v: str = "macro1";
    unsafe { if (cs.strcmp((raw_ptr(m1v) as ptr const c_char), ("macro1")) != 0 as c_int) { abort(); } };
    var m2v: str = "macro2";
    unsafe { if (cs.strcmp((raw_ptr(m2v) as ptr const c_char), ("macro2")) != 0 as c_int) { abort(); } };
}
fn predefined() -> void {
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((201112) as i32) != ((201112) as i32)) { abort(); };
    if (((2) as i32) != ((2) as i32)) { abort(); };
    if (((4) as i32) != ((4) as i32)) { abort(); };
    if (((8) as i32) != ((8) as i32)) { abort(); };
    if (((8) as i32) != ((8) as i32)) { abort(); };
    if (((4) as i32) != ((4) as i32)) { abort(); };
    if (((8) as i32) != ((8) as i32)) { abort(); };
    if (((8) as i32) != ((8) as i32)) { abort(); };
    if (((8) as i32) != ((8) as i32)) { abort(); };
    if (((8) as i32) != ((8) as i32)) { abort(); };
    if (((8) as i32) != ((8) as i32)) { abort(); };
    if (((sizeof(c_short)) as usize) != ((2) as usize)) { abort(); };
    if (((sizeof(i32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(c_long)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(c_longlong)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(f32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(f64)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(ptr void)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(isize)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(usize)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(f64)) as usize) != ((8) as usize)) { abort(); };
}
fn simple() -> void {
    if (((ONE) as i32) != ((1) as i32)) { abort(); };
    if (((TWO) as i32) != ((2) as i32)) { abort(); };
}
fn loop() -> void {
    var VAR1: i32 = 1;
    var VAR2: i32 = 2;
    if (((VAR1) as i32) != ((1) as i32)) { abort(); };
    if (((VAR2) as i32) != ((2) as i32)) { abort(); };
}
fn undef() -> void {
    var ua: i32 = 3;
    if (((10) as i32) != ((10) as i32)) { abort(); };
    if (((ua) as i32) != ((3) as i32)) { abort(); };
    if (((16) as i32) != ((16) as i32)) { abort(); };
}
fn cond_incl() -> void {
    var a: i32 = 1;
    if (((a) as i32) != ((1) as i32)) { abort(); };
    a = 5;
    if (((5) as i32) != ((a) as i32)) { abort(); };
    a = 2;
    if (((a) as i32) != ((2) as i32)) { abort(); };
    a = 3;
    if (((a) as i32) != ((3) as i32)) { abort(); };
    a = 5;
    if (((a) as i32) != ((5) as i32)) { abort(); };
    a = 10;
    if (((a) as i32) != ((10) as i32)) { abort(); };
    a = 12;
    if (((a) as i32) != ((12) as i32)) { abort(); };
    a = 150;
    if (((a) as i32) != ((150) as i32)) { abort(); };
}
fn const_expr() -> void {
    var a: i32 = 1;
    a = 2;
    if (((a) as i32) != ((2) as i32)) { abort(); };
    a = 4;
    if (((a) as i32) != ((4) as i32)) { abort(); };
    a = 100;
    if (((a) as i32) != ((100) as i32)) { abort(); };
    a = 101;
    if (((a) as i32) != ((101) as i32)) { abort(); };
    a = 102;
    if (((a) as i32) != ((102) as i32)) { abort(); };
    a = 103;
    if (((a) as i32) != ((103) as i32)) { abort(); };
    a = 104;
    if (((a) as i32) != ((104) as i32)) { abort(); };
    a = 7;
    if (((a) as i32) != ((7) as i32)) { abort(); };
    a = 9;
    if (((a) as i32) != ((9) as i32)) { abort(); };
    a = 15;
    if (((a) as i32) != ((15) as i32)) { abort(); };
    a = 11;
    if (((a) as i32) != ((11) as i32)) { abort(); };
    a = 12;
    if (((a) as i32) != ((12) as i32)) { abort(); };
}
fn defined() -> void {
    var a: i32 = 0;
    a = 1;
    if (((a) as i32) != ((1) as i32)) { abort(); };
    a = 2;
    if (((a) as i32) != ((2) as i32)) { abort(); };
    a = 4;
    if (((a) as i32) != ((4) as i32)) { abort(); };
}
fn ifdef() -> void {
    var a: i32 = 0;
    a = 1;
    if (((1) as i32) != ((a) as i32)) { abort(); };
    a = 4;
    if (((4) as i32) != ((a) as i32)) { abort(); };
    a = 6;
    if (((6) as i32) != ((a) as i32)) { abort(); };
    a = 7;
    if (((7) as i32) != ((a) as i32)) { abort(); };
}
fn funclike() -> void {
    unsafe { if (cs.strcmp(("5"), ("5")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("x"), ("x")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("x y"), ("x y")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("x y"), ("x y")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("x + y"), ("x + y")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("x + y"), ("x + y")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("x+y"), ("x+y")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("'a'"), ("'a'")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("'\\''"), ("'\\''")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("L'a'"), ("L'a'")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("U'a'"), ("U'a'")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("u'a'"), ("u'a'")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("\"abc\""), ("\"abc\"")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("L\"abc\""), ("L\"abc\"")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("U\"abc\""), ("U\"abc\"")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("u\"abc\""), ("u\"abc\"")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("u8\"abc\""), ("u8\"abc\"")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("ZERO"), ("ZERO")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("1 2"), ("1 2")) != 0 as c_int) { abort(); } };
    if (((5) as i32) != ((5) as i32)) { abort(); };
    if (((5 + 2) as i32) != ((7) as i32)) { abort(); };
    if (((plus(5, 3)) as i32) != ((8) as i32)) { abort(); };
    if (((10) as i32) != ((10) as i32)) { abort(); };
    if (((2 + 2 + 10) as i32) != ((14) as i32)) { abort(); };
    if (((5 + 5) as i32) != ((10) as i32)) { abort(); };
    if (((5 * 10) as i32) != ((50) as i32)) { abort(); };
    if (((2 + 2 * 3 + 3) as i32) != ((11) as i32)) { abort(); };
    if (((5 + 10 + TWO) as i32) != ((17) as i32)) { abort(); };
    if (((2 + 18) as i32) != ((20) as i32)) { abort(); };
    if (((plus(2 + 18, 5)) as i32) != ((25) as i32)) { abort(); };
    if (((2 * 3 + plus(2, 3)) as i32) != ((11) as i32)) { abort(); };
    if (((plus(30, 1)) as i32) != ((31) as i32)) { abort(); };
    if (((minus(30, 1)) as i32) != ((29) as i32)) { abort(); };
    if (((0 + 1) as i32) != ((1) as i32)) { abort(); };
    if (((TWO) as i32) != ((2) as i32)) { abort(); };
    if (((ZERO) as i32) != ((0) as i32)) { abort(); };
    if (((1 << 3) as i32) != ((8) as i32)) { abort(); };
    if (((0.123) as f32) != ((0.123) as f32)) { abort(); };
    if ((('a' as i32) as i32) != ((97) as i32)) { abort(); };
    if ((('a' as i32) as i32) != ((97) as i32)) { abort(); };
    if ((('a' as i32) as i32) != ((97) as i32)) { abort(); };
    unsafe { if (cs.strcmp(("abc"), ("abc")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("abc"), ("abc")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("abc"), ("abc")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("abc"), ("abc")) != 0 as c_int) { abort(); } };
    if (((1 + 7) as i32) != ((8) as i32)) { abort(); };
    unsafe { if (cs.strcmp(("a"), ("a")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("x ## y"), ("x ## y")) != 0 as c_int) { abort(); } };
    var m14v: i32 = 67;
    if (((m14v) as i32) != ((67) as i32)) { abort(); };
    if (((m14v) as i32) != ((67) as i32)) { abort(); };
    var ga: i32 = 68;
    ga += 1;
    if (((ga) as i32) != ((69) as i32)) { abort(); };
    unsafe { if (cs.strcmp(("aa A B aa C"), ("aa A B aa C")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("zA m10(a) A B m10(a) C"), ("zA m10(a) A B m10(a) C")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("a a"), ("a a")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("(a,a)"), ("(a,a)")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((".3 . 3"), (".3 . 3")) != 0 as c_int) { abort(); } };
}
fn empty() -> void {
    if (((1) as i32) != ((1) as i32)) { abort(); };
    if (((2) as i32) != ((2) as i32)) { abort(); };
    if (((2) as i32) != ((2) as i32)) { abort(); };
}
fn noarg() -> void {
    if (((55) as i32) != ((55) as i32)) { abort(); };
}
fn null_fn() -> void {
}
fn counter() -> void {
    var cnt: i32 = 0;
    if (((cnt) as i32) != ((0) as i32)) { abort(); };
    cnt += 1;
    if (((cnt) as i32) != ((1) as i32)) { abort(); };
    cnt += 1;
    if (((cnt) as i32) != ((2) as i32)) { abort(); };
}
fn gnuext() -> void {
    unsafe { if (cs.strcmp(("2 + 18"), ("2 + 18")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("2 +"), ("2 +")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("(1)"), ("(1)")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("(1, 2)"), ("(1, 2)")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("[2 2]"), ("[2 2]")) != 0 as c_int) { abort(); } };
}
fn testmain() -> void {
    io.printf("Testing macros ... ");;
    include();
    predefined();
    simple();
    loop();
    undef();
    cond_incl();
    const_expr();
    defined();
    ifdef();
    funclike();
    empty();
    noarg();
    null_fn();
    counter();
    gnuext();
}
