// source: refs/tinycc/tests/tests2/117_builtins.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// run: BOUNDS OFF:
// run:  1:1 2:1 3:1 4:1 5:1 6:1 7:1 8:1 9:1 10:1 11:1 12:1 13:1 14:1 15:1
// run: BOUNDS ON:
// run:  1:1 2:1 3:1 4:1 5:1 6:1 7:1 8:1 9:1 10:1 11:1 12:1 13:1 14:1 15:1
// c-note: __builtin_* string/memory/allocation calls become the cinclude
// c-note: string.h/stdlib.h equivalents; strchr/strrchr/strncpy/
// c-note: strcat/strncat/strdup/memcmp are extern "C" decls (not in c99.sc)
// c-note: and __builtin_abort becomes abort. __builtin_free calls are
// c-note: dropped (cinclude free is unusable for ptr void, TI-20).
// c-note: __builtin_offsetof(big_struct, a) is 0 (first member at
// c-note: offset 0) and __builtin_alloca becomes a local array;
// c-note: __TCC_BCHECK__ resolves to the BOUNDS OFF branch.
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
use st = cinclude("stdlib.h");
extern "C" {
    fn abort() -> void;
    fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char;
    fn strrchr(s: ptr const c_char, c: c_int) -> ptr c_char;
    fn strncpy(d: ptr c_char, s: ptr const c_char, n: usize) -> ptr c_char;
    fn strcat(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn strncat(d: ptr c_char, s: ptr const c_char, n: usize) -> ptr c_char;
    fn strdup(s: ptr const c_char) -> ptr c_char;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
struct big_struct { a: [262144]c_char }
var str_g: [27]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 'h' as c_char, 'i' as c_char, 'j' as c_char, 'k' as c_char, 'l' as c_char, 'm' as c_char, 'n' as c_char, 'o' as c_char, 'p' as c_char, 'q' as c_char, 'r' as c_char, 's' as c_char, 't' as c_char, 'u' as c_char, 'v' as c_char, 'w' as c_char, 'x' as c_char, 'y' as c_char, 'z' as c_char, 0 as c_char];
fn main() -> i32 {
    var p: ptr c_char = null;
    var tmp: [100]c_char = [0 as c_char, ..];
    var r: i32 = 0;
    io.printf("BOUNDS OFF:\n");
    if (r != 0) {
        abort();
    }
    r = 0;
    io.printf(" 1:%d", (r == 0) as i32);
    unsafe {
        p = cs.memcpy((&tmp[0]) as ptr void, (&str_g[0]) as ptr const void, sizeof(typeof(str_g))) as ptr c_char;
    }
    r = (p != ((&tmp[0]) as ptr c_char)) as i32;
    io.printf(" 2:%d", (r == 0) as i32);
    unsafe {
        r = memcmp(p as ptr const void, (&str_g[0]) as ptr const void, sizeof(typeof(str_g))) as i32;
    }
    io.printf(" 3:%d", (r == 0) as i32);
    unsafe {
        p = cs.memmove((&tmp[0]) as ptr void, (&str_g[0]) as ptr const void, sizeof(typeof(str_g))) as ptr c_char;
        r = memcmp(p as ptr const void, (&str_g[0]) as ptr const void, sizeof(typeof(str_g))) as i32;
    }
    io.printf(" 4:%d", (r == 0) as i32);
    unsafe {
        p = cs.memset((&tmp[0]) as ptr void, 0 as c_int, sizeof(typeof(tmp))) as ptr c_char;
    }
    r = ((p != ((&tmp[0]) as ptr c_char)) || (tmp[0] != (0 as c_char)) || (tmp[99] != (0 as c_char))) as i32;
    io.printf(" 5:%d", (r == 0) as i32);
    var slen: usize = 0;
    unsafe {
        slen = cs.strlen((&str_g[0]) as ptr const c_char);
    }
    r = (slen != (sizeof(typeof(str_g)) - 1)) as i32;
    io.printf(" 6:%d", (r == 0) as i32);
    unsafe {
        p = cs.strcpy((&tmp[0]) as ptr c_char, (&str_g[0]) as ptr const c_char);
        r = memcmp(p as ptr const void, (&str_g[0]) as ptr const void, sizeof(typeof(str_g))) as i32;
    }
    io.printf(" 7:%d", (r == 0) as i32);
    unsafe {
        p = strncpy((&tmp[0]) as ptr c_char, (&str_g[0]) as ptr const c_char, sizeof(typeof(str_g)));
        r = memcmp(p as ptr const void, (&str_g[0]) as ptr const void, sizeof(typeof(str_g))) as i32;
    }
    io.printf(" 8:%d", (r == 0) as i32);
    unsafe {
        r = cs.strcmp(p as ptr const c_char, (&str_g[0]) as ptr const c_char) as i32;
    }
    io.printf(" 9:%d", (r == 0) as i32);
    unsafe {
        r = cs.strncmp(p as ptr const c_char, (&str_g[0]) as ptr const c_char, sizeof(typeof(str_g))) as i32;
    }
    io.printf(" 10:%d", (r == 0) as i32);
    tmp[0] = 0 as c_char;
    unsafe {
        p = strcat((&tmp[0]) as ptr c_char, (&str_g[0]) as ptr const c_char);
        r = memcmp(p as ptr const void, (&str_g[0]) as ptr const void, sizeof(typeof(str_g))) as i32;
    }
    io.printf(" 11:%d", (r == 0) as i32);
    tmp[0] = 0 as c_char;
    unsafe {
        p = strncat((&tmp[0]) as ptr c_char, (&str_g[0]) as ptr const c_char, slen);
        r = memcmp(p as ptr const void, (&str_g[0]) as ptr const void, sizeof(typeof(str_g))) as i32;
    }
    io.printf(" 12:%d", (r == 0) as i32);
    unsafe {
        r = ((strchr(p as ptr const c_char, 'z' as c_int)) != ((&p[25]) as ptr c_char)) as i32;
    }
    io.printf(" 13:%d", (r == 0) as i32);
    unsafe {
        r = ((strrchr(p as ptr const c_char, 'z' as c_int)) != ((&p[25]) as ptr c_char)) as i32;
    }
    io.printf(" 14:%d", (r == 0) as i32);
    unsafe {
        p = strdup((&str_g[0]) as ptr const c_char);
        r = memcmp(p as ptr const void, (&str_g[0]) as ptr const void, sizeof(typeof(str_g))) as i32;
    }
    io.printf(" 15:%d", (r == 0) as i32);
    unsafe {
        p = st.malloc(100 as usize) as ptr c_char;
        cs.memset(p as ptr void, 0 as c_int, 100 as usize);
        p = st.realloc(p as ptr void, 1000 as usize) as ptr c_char;
        cs.memset(p as ptr void, 0 as c_int, 1000 as usize);
    }
    unsafe {
        p = st.calloc(10 as usize, 10 as usize) as ptr c_char;
        cs.memset(p as ptr void, 0 as c_int, 100 as usize);
    }
    var abuf: [100]c_char = [0 as c_char, ..];
    unsafe {
        cs.memset((&abuf[0]) as ptr void, 0 as c_int, 100 as usize);
    }
    io.printf("\n");
    return 0;
}
