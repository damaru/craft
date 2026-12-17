// source: refs/tinycc/tests/tests2/28_strings.c
// tags: portable c89 needs-libc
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
// c-note: strncpy/strcat/strchr/strrchr/memcmp are extern decls
// c-note: (absent from c99.sc); string literals for them become
// c-note: named str constants passed via raw_ptr inside unsafe.
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
extern "C" {
    fn strncpy(d: ptr c_char, s: ptr const c_char, n: usize) -> ptr c_char;
    fn strcat(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char;
    fn strrchr(s: ptr const c_char, c: c_int) -> ptr c_char;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
const lit_gosh: str = "gosh";
const lit_bang: str = "!";
const lit_apple: str = "apple";
const lit_goere: str = "goere";
const lit_zebra: str = "zebra";
const lit_goerg: str = "goerg";
const lit_grgr: str = "grgr";
fn main() -> i32 {
    var a: [10]c_char = [0 as c_char, ..];
    var r: i32 = 0;
    var p: ptr c_char = null;
    unsafe {
        cs.strcpy((&a[0]) as ptr c_char, "hello");
        io.printf("%s\n", (&a[0]) as ptr c_char);
        strncpy((&a[0]) as ptr c_char, raw_ptr(lit_gosh) as ptr const c_char, 2 as usize);
        io.printf("%s\n", (&a[0]) as ptr c_char);
        r = cs.strcmp((&a[0]) as ptr const c_char, raw_ptr(lit_apple) as ptr const c_char) as i32;
        io.printf("%d\n", (r > 0) as i32);
        r = cs.strcmp((&a[0]) as ptr const c_char, raw_ptr(lit_goere) as ptr const c_char) as i32;
        io.printf("%d\n", (r > 0) as i32);
        r = cs.strcmp((&a[0]) as ptr const c_char, raw_ptr(lit_zebra) as ptr const c_char) as i32;
        io.printf("%d\n", (r < 0) as i32);
        r = cs.strlen((&a[0]) as ptr const c_char) as i32;
        io.printf("%d\n", r);
        strcat((&a[0]) as ptr c_char, raw_ptr(lit_bang) as ptr const c_char);
        io.printf("%s\n", (&a[0]) as ptr c_char);
        r = cs.strncmp((&a[0]) as ptr const c_char, raw_ptr(lit_apple) as ptr const c_char, 2 as usize) as i32;
        io.printf("%d\n", (r > 0) as i32);
        r = cs.strncmp((&a[0]) as ptr const c_char, raw_ptr(lit_goere) as ptr const c_char, 2 as usize) as i32;
        io.printf("%d\n", (r == 0) as i32);
        r = cs.strncmp((&a[0]) as ptr const c_char, raw_ptr(lit_goerg) as ptr const c_char, 2 as usize) as i32;
        io.printf("%d\n", (r == 0) as i32);
        r = cs.strncmp((&a[0]) as ptr const c_char, raw_ptr(lit_zebra) as ptr const c_char, 2 as usize) as i32;
        io.printf("%d\n", (r < 0) as i32);
        p = strchr((&a[0]) as ptr const c_char, 'o' as c_int);
        io.printf("%s\n", p);
        p = strrchr((&a[0]) as ptr const c_char, 'l' as c_int);
        io.printf("%s\n", p);
        io.printf("%d\n", ((strrchr((&a[0]) as ptr const c_char, 'x' as c_int)) == null) as i32);
        cs.memset((&a[1]) as ptr void, 'r' as c_int, 4 as usize);
        io.printf("%s\n", (&a[0]) as ptr c_char);
        cs.memcpy((&a[2]) as ptr void, (&a[0]) as ptr const void, 2 as usize);
        io.printf("%s\n", (&a[0]) as ptr c_char);
        r = memcmp((&a[0]) as ptr const void, raw_ptr(lit_apple) as ptr const void, 4 as usize) as i32;
        io.printf("%d\n", (r > 0) as i32);
        r = memcmp((&a[0]) as ptr const void, raw_ptr(lit_grgr) as ptr const void, 4 as usize) as i32;
        io.printf("%d\n", (r == 0) as i32);
        r = memcmp((&a[0]) as ptr const void, raw_ptr(lit_zebra) as ptr const void, 4 as usize) as i32;
        io.printf("%d\n", (r < 0) as i32);
    }
    return 0;
}
