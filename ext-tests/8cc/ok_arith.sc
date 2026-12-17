// source: refs/8cc/test/arith.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: test.h expect/expectf macros are expanded by hand to
// c-note: abort-on-mismatch comparisons; print("...") is written as the
// c-note: printf of the same Testing text. Post/pre-increment used as a
// c-note: value is sequenced with a temp. Ternary expressions become
// c-note: if expressions, including the GNU omitted-middle-operand form
// c-note: (0 ?: 52). Comma expressions are sequenced. Unsigned literals
// c-note: above i32 range live in typed u32 locals; -1 > 1U is
// c-note: written with explicit c_uint arithmetic.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn test_basic() -> void {
    if (((0) as i32) != ((0) as i32)) { abort(); };
    if (((1 + 2) as i32) != ((3) as i32)) { abort(); };
    if (((1 + 2) as i32) != ((3) as i32)) { abort(); };
    if (((1 + 2 + 3 + 4) as i32) != ((10) as i32)) { abort(); };
    if (((1 + 2 * 3 + 4) as i32) != ((11) as i32)) { abort(); };
    if (((1 * 2 + 3 * 4) as i32) != ((14) as i32)) { abort(); };
    if (((4 / 2 + 6 / 3) as i32) != ((4) as i32)) { abort(); };
    if (((24 / 2 / 3) as i32) != ((4) as i32)) { abort(); };
    if (((24 % 7) as i32) != ((3) as i32)) { abort(); };
    if (((24 % 3) as i32) != ((0) as i32)) { abort(); };
    if ((('a' as i32 + 1) as i32) != ((98) as i32)) { abort(); };
    var a: i32 = 0 - 1;
    if (((a) as i32) != ((0 - 1) as i32)) { abort(); };
    if (((a) as i32) != ((0 - 1) as i32)) { abort(); };
    if (((a + 1) as i32) != ((0) as i32)) { abort(); };
    if (((1) as i32) != ((1) as i32)) { abort(); };
    var bigu: u32 = 4000000001;
    if (((bigu % (2 as u32)) as i32) != ((1) as i32)) { abort(); };
}
fn test_relative() -> void {
    var bigu: u32 = 4294967295;
    if (((1 > 0) as i32) != ((1) as i32)) { abort(); };
    if (((0 < 1) as i32) != ((1) as i32)) { abort(); };
    if (((1 < 0) as i32) != ((0) as i32)) { abort(); };
    if (((0 > 1) as i32) != ((0) as i32)) { abort(); };
    if (((1 > 1) as i32) != ((0) as i32)) { abort(); };
    if (((1 < 1) as i32) != ((0) as i32)) { abort(); };
    if (((1 >= 0) as i32) != ((1) as i32)) { abort(); };
    if (((0 <= 1) as i32) != ((1) as i32)) { abort(); };
    if (((1 <= 0) as i32) != ((0) as i32)) { abort(); };
    if (((0 >= 1) as i32) != ((0) as i32)) { abort(); };
    if (((1 >= 1) as i32) != ((1) as i32)) { abort(); };
    if (((1 <= 1) as i32) != ((1) as i32)) { abort(); };
    if (((bigu > 1) as i32) != ((1) as i32)) { abort(); };
    if (((1 < bigu) as i32) != ((1) as i32)) { abort(); };
    if (((bigu >= 1) as i32) != ((1) as i32)) { abort(); };
    if (((1 <= bigu) as i32) != ((1) as i32)) { abort(); };
    if (((((0 as u32) - (1 as u32)) > 1) as i32) != ((1) as i32)) { abort(); };
    if (((((0 as u32) - (1 as u32)) >= 1) as i32) != ((1) as i32)) { abort(); };
    if (((((0 as c_long) - (1 as c_long)) > (1 as c_long)) as i32) != ((0) as i32)) { abort(); };
    if (((((0 as c_long) - (1 as c_long)) >= (1 as c_long)) as i32) != ((0) as i32)) { abort(); };
    if (((1.0 < 0.0) as i32) != ((0) as i32)) { abort(); };
    if (((0.0 < 1.0) as i32) != ((1) as i32)) { abort(); };
}
fn test_inc_dec() -> void {
    var a: i32 = 15;
    var t: i32 = a;
    a = a + 1;
    if (((t) as i32) != ((15) as i32)) { abort(); };
    if (((a) as i32) != ((16) as i32)) { abort(); };
    var t2: i32 = a;
    a = a - 1;
    if (((t2) as i32) != ((16) as i32)) { abort(); };
    if (((a) as i32) != ((15) as i32)) { abort(); };
    a = a - 1;
    if (((a) as i32) != ((14) as i32)) { abort(); };
    if (((a) as i32) != ((14) as i32)) { abort(); };
    a = a + 1;
    if (((a) as i32) != ((15) as i32)) { abort(); };
    if (((a) as i32) != ((15) as i32)) { abort(); };
}
fn test_bool() -> void {
    if (((!true) as i32) != ((0) as i32)) { abort(); };
    if (((!false) as i32) != ((1) as i32)) { abort(); };
}
fn test_ternary() -> void {
    if (((if (1 + 2) != 0 { 51 } else { 52 }) as i32) != ((51) as i32)) { abort(); };
    if (((if (1 - 1) != 0 { 51 } else { 52 }) as i32) != ((52) as i32)) { abort(); };
    if (((if (1 - 1) != 0 { 51 } else { 52 / 2 }) as i32) != ((26) as i32)) { abort(); };
    if (((if (1 - 0) != 0 { 51 / 3 } else { 52 }) as i32) != ((17) as i32)) { abort(); };
    if (((if 0 != 0 { 0 } else { 52 }) as i32) != ((52) as i32)) { abort(); };
    if (((if (1 + 2) != 0 { 1 + 2 } else { 52 }) as i32) != ((3) as i32)) { abort(); };
}
fn test_unary() -> void {
    var x: c_char = 2 as c_char;
    var y: c_short = 2 as c_short;
    var z: i32 = 2;
    if (((0 - (x as i32)) as i32) != ((0 - 2) as i32)) { abort(); };
    if (((0 - (y as i32)) as i32) != ((0 - 2) as i32)) { abort(); };
    if (((0 - z) as i32) != ((0 - 2) as i32)) { abort(); };
}
fn test_comma() -> void {
    var cm: i32 = 1;
    cm = 3;
    if (((cm) as i32) != ((3) as i32)) { abort(); };
    var cmf: f64 = 1.0;
    cmf = 3.0;
    cmf = 5.0;
    cmf = 7.0;
    if (((cmf) as f32) != ((7.0) as f32)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing basic arithmetic ... ");;
    test_basic();
    test_relative();
    test_inc_dec();
    test_bool();
    test_unary();
    test_ternary();
    test_comma();
}
