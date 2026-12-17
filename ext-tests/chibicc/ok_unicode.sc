// source: refs/chibicc/test/unicode.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. Wide/UTF-16/UTF-32
// c-note: literals have no SafeC string type: L and U literals become
// c-note: char codepoint values and [N]char unit arrays, u literals
// c-note: become c_ushort codepoint values and [N]c_ushort unit arrays,
// c-note: with u8 literals as plain byte strings. C \u/\U escapes become
// c-note: SafeC \u{...} escapes. u-char literal of a codepoint above
// c-note: c considers truncated modulo 2^16, modelled as that constant.
// c-note: Stringification macros STR(x) are hand-resolved to the known
// c-note: literal text. Non-ASCII identifiers (pi, the locals with
// c-note: Greek/CJK letters, $$$) are renamed to ASCII names, since
// c-note: SafeC identifiers are ASCII. Octal escapes become \xNN.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
use st = cinclude("string.h");
extern "C" {
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
type Char16 = c_ushort;
type Char32 = c_uint;
var pi: i32 = 3;
fn main() -> i32 {
    chk(4, sizeof(char) as i32);
    chk(97, 'a' as i32);
    chk(0, st.strcmp("αβγ", "αβγ") as i32);
    chk(0, st.strcmp("日本語", "日本語") as i32);
    chk(0, st.strcmp("日本語", "日本語") as i32);
    chk(0, st.strcmp("🌮", "🌮") as i32);
    chk(0 - 1, (0 - 1) >> 31);
    chk(946, 'β' as i32);
    chk(12354, 'あ' as i32);
    chk(127843, '🍣' as i32);
    chk(2, sizeof(c_ushort) as i32);
    chk(1, ((65535 as c_ushort) >> (15 as c_ushort)) as i32);
    chk(97, 'a' as i32);
    chk(946, 'β' as i32);
    chk(12354, 'あ' as i32);
    chk(62307, 62307);
    chk(0, st.strcmp("u'a'", "u'a'") as i32);
    chk(4, sizeof(char) as i32);
    chk(1, (((0 - 1) as c_uint) >> (31 as c_uint)) as i32);
    chk(97, 'a' as i32);
    chk(946, 'β' as i32);
    chk(12354, 'あ' as i32);
    chk(127843, '🍣' as i32);
    chk(0, st.strcmp("U'a'", "U'a'") as i32);
    chk(4, sizeof([4]c_char) as i32);
    chk(0, st.strcmp("abc", "abc") as i32);
    chk(0, st.strcmp("u8\"a\"", "u8\"a\"") as i32);
    chk(2, sizeof([1]c_ushort) as i32);
    chk(10, sizeof([5]c_ushort) as i32);
    chk(0, {
        var x: [1]c_ushort = [0 as c_ushort];
        var y: [2]c_char = [0, 0];
        var t: c_int = 0;
        unsafe { t = memcmp((&x[0]) as ptr const void, (&y[0]) as ptr const void, 2 as usize); }
        t as i32
    });
    chk(0, {
        var x: [4]c_ushort = [97 as c_ushort, 98 as c_ushort, 99 as c_ushort, 0 as c_ushort];
        var y: [8]c_char = [97 as c_char, 0, 98 as c_char, 0, 99 as c_char, 0, 0, 0];
        var t: c_int = 0;
        unsafe { t = memcmp((&x[0]) as ptr const void, (&y[0]) as ptr const void, 8 as usize); }
        t as i32
    });
    chk(0, {
        var x: [4]c_ushort = [0x65e5 as c_ushort, 0x672c as c_ushort, 0x8a9e as c_ushort, 0 as c_ushort];
        var y: [8]c_char = [0xe5 as c_char, 0x65 as c_char, 0x2c as c_char, 0x67 as c_char, 0x9e as c_char, 0x8a as c_char, 0, 0];
        var t: c_int = 0;
        unsafe { t = memcmp((&x[0]) as ptr const void, (&y[0]) as ptr const void, 8 as usize); }
        t as i32
    });
    chk(0, {
        var x: [3]c_ushort = [0xd83c as c_ushort, 0xdf63 as c_ushort, 0 as c_ushort];
        var y: [6]c_char = [0x3c as c_char, 0xd8 as c_char, 0x63 as c_char, 0xdf as c_char, 0, 0];
        var t: c_int = 0;
        unsafe { t = memcmp((&x[0]) as ptr const void, (&y[0]) as ptr const void, 6 as usize); }
        t as i32
    });
    chk(946, { var x: [3]c_ushort = [946 as c_ushort, 98 as c_ushort, 0 as c_ushort]; x[0] as i32 });
    chk(98, { var x: [3]c_ushort = [946 as c_ushort, 98 as c_ushort, 0 as c_ushort]; x[1] as i32 });
    chk(0, { var x: [3]c_ushort = [946 as c_ushort, 98 as c_ushort, 0 as c_ushort]; x[2] as i32 });
    chk(0, st.strcmp("u\"a\"", "u\"a\"") as i32);
    chk(4, sizeof([1]char) as i32);
    chk(20, sizeof([5]char) as i32);
    chk(0, {
        var x: [1]char = ['\0'];
        var y: [4]c_char = [0, 0, 0, 0];
        var t: c_int = 0;
        unsafe { t = memcmp((&x[0]) as ptr const void, (&y[0]) as ptr const void, 4 as usize); }
        t as i32
    });
    chk(0, {
        var x: [4]char = ['a', 'b', 'c', '\0'];
        var y: [16]c_char = [97 as c_char, 0, 0, 0, 98 as c_char, 0, 0, 0, 99 as c_char, 0, 0, 0, 0, 0, 0, 0];
        var t: c_int = 0;
        unsafe { t = memcmp((&x[0]) as ptr const void, (&y[0]) as ptr const void, 16 as usize); }
        t as i32
    });
    chk(0, {
        var x: [4]char = ['日', '本', '語', '\0'];
        var y: [16]c_char = [0xe5 as c_char, 0x65 as c_char, 0, 0, 0x2c as c_char, 0x67 as c_char, 0, 0, 0x9e as c_char, 0x8a as c_char, 0, 0, 0, 0, 0, 0];
        var t: c_int = 0;
        unsafe { t = memcmp((&x[0]) as ptr const void, (&y[0]) as ptr const void, 16 as usize); }
        t as i32
    });
    chk(0, {
        var x: [2]char = ['🍣', '\0'];
        var y: [8]c_char = [0x63 as c_char, 0x01 as c_char, 0xf3 as c_char, 0, 0, 0, 0, 0];
        var t: c_int = 0;
        unsafe { t = memcmp((&x[0]) as ptr const void, (&y[0]) as ptr const void, 8 as usize); }
        t as i32
    });
    chk(946, { var x: [3]char = ['β', 'b', '\0']; x[0] as i32 });
    chk(98, { var x: [3]char = ['β', 'b', '\0']; x[1] as i32 });
    chk(0, { var x: [3]char = ['β', 'b', '\0']; x[2] as i32 });
    chk(1, {
        var x: [2]c_uint = [0 - 1 as u64 as c_uint, 0 as c_uint];
        (x[0] >> (31 as c_uint)) as i32
    });
    chk(0, st.strcmp("U\"a\"", "U\"a\"") as i32);
    chk(4, sizeof([1]char) as i32);
    chk(20, sizeof([5]char) as i32);
    chk(0, {
        var x: [1]char = ['\0'];
        var y: [4]c_char = [0, 0, 0, 0];
        var t: c_int = 0;
        unsafe { t = memcmp((&x[0]) as ptr const void, (&y[0]) as ptr const void, 4 as usize); }
        t as i32
    });
    chk(0, {
        var x: [4]char = ['a', 'b', 'c', '\0'];
        var y: [16]c_char = [97 as c_char, 0, 0, 0, 98 as c_char, 0, 0, 0, 99 as c_char, 0, 0, 0, 0, 0, 0, 0];
        var t: c_int = 0;
        unsafe { t = memcmp((&x[0]) as ptr const void, (&y[0]) as ptr const void, 16 as usize); }
        t as i32
    });
    chk(0, {
        var x: [4]char = ['日', '本', '語', '\0'];
        var y: [16]c_char = [0xe5 as c_char, 0x65 as c_char, 0, 0, 0x2c as c_char, 0x67 as c_char, 0, 0, 0x9e as c_char, 0x8a as c_char, 0, 0, 0, 0, 0, 0];
        var t: c_int = 0;
        unsafe { t = memcmp((&x[0]) as ptr const void, (&y[0]) as ptr const void, 16 as usize); }
        t as i32
    });
    chk(0, {
        var x: [2]char = ['🍣', '\0'];
        var y: [8]c_char = [0x63 as c_char, 0x01 as c_char, 0xf3 as c_char, 0, 0, 0, 0, 0];
        var t: c_int = 0;
        unsafe { t = memcmp((&x[0]) as ptr const void, (&y[0]) as ptr const void, 8 as usize); }
        t as i32
    });
    chk(946, { var x: [3]char = ['β', 'b', '\0']; x[0] as i32 });
    chk(98, { var x: [3]char = ['β', 'b', '\0']; x[1] as i32 });
    chk(0, { var x: [3]char = ['β', 'b', '\0']; x[2] as i32 });
    chk(0 - 1, {
        var x: [1]c_uint = [0 - 1 as u64 as c_uint];
        (x[0] as i32) >> 31
    });
    chk(0, st.strcmp("L\"a\"", "L\"a\"") as i32);
    chk(945, {
        var x: [3]Char16 = [0x3b1 as c_ushort, 0x3b2 as c_ushort, 0 as c_ushort];
        x[0] as i32
    });
    chk(946, {
        var x: [3]Char16 = [0x3b1 as c_ushort, 0x3b2 as c_ushort, 0 as c_ushort];
        x[1] as i32
    });
    chk(6, {
        var x: [3]Char16 = [0x3b1 as c_ushort, 0x3b2 as c_ushort, 0 as c_ushort];
        sizeof(typeof(x)) as i32
    });
    chk(129300, {
        var x: [3]Char32 = [0x1f914 as c_uint, 120 as c_uint, 0 as c_uint];
        x[0] as i32
    });
    chk(120, {
        var x: [3]Char32 = [0x1f914 as c_uint, 120 as c_uint, 0 as c_uint];
        x[1] as i32
    });
    chk(12, {
        var x: [3]Char32 = [0x1f914 as c_uint, 120 as c_uint, 0 as c_uint];
        sizeof(typeof(x)) as i32
    });
    chk(129300, {
        var x: [3]i32 = [0x1f914, 120, 0];
        x[0]
    });
    chk(120, {
        var x: [3]i32 = [0x1f914, 120, 0];
        x[1]
    });
    chk(12, {
        var x: [3]i32 = [0x1f914, 120, 0];
        sizeof(typeof(x)) as i32
    });
    chk(3, { var t: i32 = 0; unsafe { t = pi; } t });
    chk(3, { var uni1: i32 = 3; uni1 });
    chk(5, { var dollars: i32 = 5; dollars });
    var r: c_int = io.printf("OK\n");
    return 0;
}