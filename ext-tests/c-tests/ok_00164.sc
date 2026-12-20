// source: refs/c-testsuite/tests/single-exec/00164.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// run: 134
// run: 134
// run: 0
// run: 1
// run: 1
// run: 1
// run: 1
// run: 46
// run: 1, 0
// run: 0, 1
// run: 1
// run: 1916
// run: 1916
// run: 64
// run: 4
// c-note: (y = c + d) is hoisted into a statement before the printf; the
// int conditions of && and | are written as != 0 comparisons and the bool
// results are cast with as; a | b ^ c & d needs explicit parentheses
// because SafeC allows one bitwise operator per chain
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var a: i32 = 12;
    var b: i32 = 34;
    var c: i32 = 56;
    var d: i32 = 78;
    var e: i32 = 0;
    var f: i32 = 1;
    var x: i32 = 0;
    var y: i32 = 0;
    var r1: c_int = printf("%d\n", c + d);
    y = c + d;
    var r2: c_int = printf("%d\n", y);
    var r3: c_int = printf("%d\n", ((e != 0) || ((e != 0) && (f != 0))) as i32);
    var r4: c_int = printf("%d\n", ((e != 0) || ((f != 0) && (f != 0))) as i32);
    var r5: c_int = printf("%d\n", (((e != 0) && (e != 0)) || (f != 0)) as i32);
    var r6: c_int = printf("%d\n", (((e != 0) && (f != 0)) || (f != 0)) as i32);
    var r7: c_int = printf("%d\n", (((a != 0) && (f != 0)) as i32) | f);
    var r8: c_int = printf("%d\n", a | (b ^ (c & d)));
    var r9: c_int = printf("%d, %d\n", (a == a) as i32, (a == b) as i32);
    var r10: c_int = printf("%d, %d\n", (a != a) as i32, (a != b) as i32);
    var r11: c_int = printf("%d\n", ((a != b) && (c != d)) as i32);
    var r12: c_int = printf("%d\n", a + b * c / f);
    var r13: c_int = printf("%d\n", a + b * c / f);
    var r14: c_int = printf("%d\n", (4 << 4));
    var r15: c_int = printf("%d\n", (64 >> 4));
    return 0;
} }