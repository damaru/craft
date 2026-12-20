// source: refs/c-testsuite/tests/single-exec/00173.c
// tags: portable c89 needs-libc needs-cpp
// review: fixed the first printf printed a literal instead of the char array a
// run: hello
// run: h: 104
// run: e: 101
// run: l: 108
// run: l: 108
// run: o: 111
// run: copied string is hello
// c-note: *a on the string a is a[0]; the pointer loop walks b until the
// NUL; *dest++ = *src++ is the store plus two pointer steps
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var x: i32 = 'a' as i32;
    var y: c_char = x as c_char;
    var a: [6]c_char = [104, 101, 108, 108, 111, 0];
    var r1: c_int = printf("%s\n", raw_ptr(a) as ptr const c_char);
    var c: i32 = 0;
    c = a[0] as i32;
    var b: ptr c_char = null;
    b = raw_ptr(a) as ptr c_char;
    while ((*b) as i32 != 0) {
        var r2: c_int = printf("%c: %d\n", *b, (*b) as i32);
        b = b + 1;
    }
    var destarray: [10]c_char = [0, ..];
    var dest: ptr c_char = raw_ptr(destarray);
    var src: ptr c_char = raw_ptr(a) as ptr c_char;
    while ((*src) as i32 != 0) {
        *dest = *src;
        dest = dest + 1;
        src = src + 1;
    }
    *dest = 0;
    var r3: c_int = printf("copied string is %s\n", raw_ptr(destarray) as ptr const c_char);
    return 0;
} }