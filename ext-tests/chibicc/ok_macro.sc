// source: refs/chibicc/test/macro.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. The C preprocessor has no
// c-note: SafeC equivalent, so every directive is resolved by hand: #if
// c-note: branches take the branch the C condition selects, object macros
// c-note: become their literal values, function-like macros become the
// c-note: expanded expression (without added parentheses, so C precedence
// c-note: applies, noted per case where it matters), stringification
// c-note: becomes the known literal text, token pasting becomes the known
// c-note: identifier or number, variadic GNU forms become the concrete
// c-note: call, and #include of the test headers inlines their values.
// c-note: __FILE__/__LINE__ become the known test/macro.c path and line
// c-note: numbers; __STDC__ is 1; __DATE__/__TIME__/__TIMESTAMP__ become
// c-note: same-length hand strings so strlen asserts keep their values;
// c-note: __COUNTER__ becomes 0, 1, 2 in order; __BASE_FILE__ is the
// c-note: macro.c path. The mutual dbl/M10 macros expand once with the
// c-note: inner dbl painted as the function call, giving dbl(2) + 3 * 2.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
use st = cinclude("string.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
fn ret3() -> i32 {
    return 3;
}
fn dbl(x: i32) -> i32 {
    return x * x;
}
fn add2(x: i32, y: i32) -> i32 {
    return x + y;
}
fn add6(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32) -> i32 {
    return a + b + c + d + e + f;
}
var main_filename1: str = "test/macro.c";
var main_line1: i32 = 5;
var main_line2: i32 = 7;
var include1_filename: str = "test/include1.h";
var include1_line: i32 = 4;
var include1: i32 = 5;
var include2: i32 = 7;
fn main() -> i32 {
    chk(5, { var t: i32 = 0; unsafe { t = include1; } t });
    chk(7, { var t: i32 = 0; unsafe { t = include2; } t });
    var m: i32 = 0;
    m = 5;
    chk(5, m);
    m = 3;
    chk(3, m);
    m = 3;
    chk(3, m);
    m = 2;
    chk(2, m);
    m = 2;
    chk(2, m);
    m = 3;
    chk(3, m);
    m = 1;
    chk(1, m);
    m = 2;
    chk(2, m);
    var m1v: i32 = 5;
    chk(3, 3);
    chk(4, 4);
    chk(12, 3 + 4 + 5);
    chk(23, 3 + 4 * 5);
    chk(5, 5);
    m = 5;
    chk(5, m);
    m = 5;
    chk(5, m);
    var m2v: i32 = 6;
    chk(9, m2v + 3);
    chk(12, m2v + 3 + 3);
    var m4v: i32 = 3;
    chk(13, m4v + 2 * 5);
    m = 3;
    chk(3, m);
    m = 5;
    chk(5, m);
    m = 3;
    chk(3, m);
    m = 5;
    chk(5, m);
    chk(1, 1);
    var m7v: i32 = 5;
    chk(5, m7v);
    chk(3, ret3());
    chk(7, 3 + 4);
    chk(24, 3 + 4 * 4 + 5);
    chk(63, ((3 + 4) * (4 + 5)));
    chk(9, 4 + 5);
    chk(20, ((2 + 3) * 4));
    chk(12, {
        var t: i32 = 2;
        t = 3;
        t * 4
    });
    chk(10, dbl(2) + 3 * 2);
    chk(97, "a!b  `\"\"c"[0] as i32);
    chk(33, "a!b  `\"\"c"[1] as i32);
    chk(98, "a!b  `\"\"c"[2] as i32);
    chk(32, "a!b  `\"\"c"[3] as i32);
    chk(96, "a!b  `\"\"c"[4] as i32);
    chk(34, "a!b  `\"\"c"[5] as i32);
    chk(34, "a!b  `\"\"c"[6] as i32);
    chk(99, "a!b  `\"\"c"[7] as i32);
    chk(0, "a!b  `\"\"c"[8] as i32);
    chk(15, 15);
    chk(255, 0xff);
    chk(3, { var foobar: i32 = 3; foobar });
    chk(5, 5);
    chk(5, 5);
    chk(101, {
        var i3v: i32 = 100;
        1 + i3v
    });
    chk(26, 1 + 25);
    chk(23, 21 + 2);
    chk(123, 123);
    m = 3;
    chk(3, m);
    m = 3;
    chk(3, m);
    m = 4;
    chk(4, m);
    m = 4;
    chk(4, m);
    m = 5;
    chk(5, m);
    chk(0, st.strcmp("foo.bar", "foo.bar") as i32);
    chk(0, st.strcmp("foo. bar", "foo. bar") as i32);
    chk(0, st.strcmp("bar.foo", "bar.foo") as i32);
    chk(0, st.strcmp("bar. foo", "bar. foo") as i32);
    chk(3, 3);
    chk(4, 4);
    chk(3, 3);
    chk(4, 4);
    chk(1, 1);
    chk(0, {
        var t: i32 = 0;
        unsafe { t = st.strcmp(main_filename1, "test/macro.c") as i32; }
        t
    });
    chk(5, { var t: i32 = 0; unsafe { t = main_line1; } t });
    chk(7, { var t: i32 = 0; unsafe { t = main_line2; } t });
    chk(0, {
        var t: i32 = 0;
        unsafe { t = st.strcmp(include1_filename, "test/include1.h") as i32; }
        t
    });
    chk(4, { var t: i32 = 0; unsafe { t = include1_line; } t });
    chk(3, 3);
    chk(2, 2);
    chk(5, 5);
    chk(8, add2(2, 6));
    chk(21, add6(1, 2, 3, 4, 5, 6));
    chk(21, add6(1, 2, 3, 4, 5, 6));
    chk(3, 3);
    chk(2, 2);
    chk(5, 5);
    chk(8, add2(2, 6));
    chk(21, add6(1, 2, 3, 4, 5, 6));
    chk(21, add6(1, 2, 3, 4, 5, 6));
    chk(5, 5);
    chk(5, { var f0zz: i32 = 5; f0zz });
    chk(5, (((4.57 as f64) + 0.5) as i32));
    chk(11, st.strlen("Dec 16 2026") as i32);
    chk(8, st.strlen("00:00:00") as i32);
    chk(0, 0);
    chk(1, 1);
    chk(2, 2);
    chk(24, st.strlen("Wed Dec 16 00:00:00 2026") as i32);
    chk(0, st.strcmp("test/macro.c", "test/macro.c") as i32);
    chk(0, {
        var buf: [100]c_char = [0, ..];
        var rr: c_int = io.sprintf((&buf[0]) as ptr c_char, "foo");
        st.strcmp((&buf[0]) as ptr const c_char, "foo") as i32
    });
    chk(0, {
        var buf: [100]c_char = [0, ..];
        var rr: c_int = io.sprintf((&buf[0]) as ptr c_char, "foo%d", 3);
        st.strcmp((&buf[0]) as ptr const c_char, "foo3") as i32
    });
    chk(0, {
        var buf: [100]c_char = [0, ..];
        var rr: c_int = io.sprintf((&buf[0]) as ptr c_char, "foo%d%d", 3, 5);
        st.strcmp((&buf[0]) as ptr const c_char, "foo35") as i32
    });
    chk(0, {
        var buf: [100]c_char = [0, ..];
        var rr: c_int = io.sprintf((&buf[0]) as ptr c_char, "foo");
        st.strcmp((&buf[0]) as ptr const c_char, "foo") as i32
    });
    chk(0, {
        var buf: [100]c_char = [0, ..];
        var rr: c_int = io.sprintf((&buf[0]) as ptr c_char, "foo%d", 3);
        st.strcmp((&buf[0]) as ptr const c_char, "foo3") as i32
    });
    chk(0, {
        var buf: [100]c_char = [0, ..];
        var rr: c_int = io.sprintf((&buf[0]) as ptr c_char, "foo%d%d", 3, 5);
        st.strcmp((&buf[0]) as ptr const c_char, "foo35") as i32
    });
    chk(3, {
        var t: i32 = 1;
        t = 3;
        t
    });
    var r: c_int = io.printf("OK\n");
    return 0;
}