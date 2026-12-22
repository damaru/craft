// source: refs/c-testsuite/tests/single-exec/00179.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: hello
// run: gollo
// run: 1
// run: 1
// run: 1
// run: 5
// run: gollo!
// run: 1
// run: 1
// run: 1
// run: 1
// run: ollo!
// run: lo!
// run: 1
// run: grrrr!
// run: grgrr!
// run: 1
// run: 1
// run: 1
// c-note: the array a is passed with raw_ptr; the string arguments are str
// literals passed as ptr const c_char; the comparison results and the usize
// lengths are cast with as for the variadic printf; memcmp is declared with
// ptr const c_char parameters so the literals fit directly
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn strncpy(d: ptr c_char, s: ptr const c_char, n: usize) -> ptr c_char;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn strlen(s: ptr const c_char) -> usize;
    fn strcat(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn strncmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int;
    fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char;
    fn strrchr(s: ptr const c_char, c: c_int) -> ptr c_char;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
    fn memcmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int;
}
fn main() -> i32 { unsafe {
    var a: [10]c_char = [0, ..];
    strcpy(raw_ptr(a), "hello");
    var r1: c_int = printf("%s\n", raw_ptr(a) as ptr const c_char);
    strncpy(raw_ptr(a), "gosh", 2);
    var r2: c_int = printf("%s\n", raw_ptr(a) as ptr const c_char);
    var r3: c_int = printf("%d\n", (strcmp(raw_ptr(a) as ptr const c_char, "apple") > 0) as i32);
    var r4: c_int = printf("%d\n", (strcmp(raw_ptr(a) as ptr const c_char, "goere") > 0) as i32);
    var r5: c_int = printf("%d\n", (strcmp(raw_ptr(a) as ptr const c_char, "zebra") < 0) as i32);
    var r6: c_int = printf("%d\n", strlen(raw_ptr(a) as ptr const c_char) as i32);
    strcat(raw_ptr(a), "!");
    var r7: c_int = printf("%s\n", raw_ptr(a) as ptr const c_char);
    var r8: c_int = printf("%d\n", (strncmp(raw_ptr(a) as ptr const c_char, "apple", 2) > 0) as i32);
    var r9: c_int = printf("%d\n", (strncmp(raw_ptr(a) as ptr const c_char, "goere", 2) == 0) as i32);
    var r10: c_int = printf("%d\n", (strncmp(raw_ptr(a) as ptr const c_char, "goerg", 2) == 0) as i32);
    var r11: c_int = printf("%d\n", (strncmp(raw_ptr(a) as ptr const c_char, "zebra", 2) < 0) as i32);
    var r12: c_int = printf("%s\n", strchr(raw_ptr(a) as ptr const c_char, 'o' as c_int) as ptr const c_char);
    var r13: c_int = printf("%s\n", strrchr(raw_ptr(a) as ptr const c_char, 'l' as c_int) as ptr const c_char);
    var r14: c_int = printf("%d\n", (strrchr(raw_ptr(a) as ptr const c_char, 'x' as c_int) == null) as i32);
    memset((&a[1]) as ptr void, 'r' as c_int, 4);
    var r15: c_int = printf("%s\n", raw_ptr(a) as ptr const c_char);
    memcpy((&a[2]) as ptr void, raw_ptr(a) as ptr void, 2);
    var r16: c_int = printf("%s\n", raw_ptr(a) as ptr const c_char);
    var r17: c_int = printf("%d\n", (memcmp(raw_ptr(a) as ptr const c_char, "apple", 4) > 0) as i32);
    var r18: c_int = printf("%d\n", (memcmp(raw_ptr(a) as ptr const c_char, "grgr", 4) == 0) as i32);
    var r19: c_int = printf("%d\n", (memcmp(raw_ptr(a) as ptr const c_char, "zebra", 4) < 0) as i32);
    return 0;
} }