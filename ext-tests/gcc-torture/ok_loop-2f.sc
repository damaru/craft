// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-2f.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: <sys/mman.h> / <fcntl.h> have no cinclude support, so open
// c-note: and mmap are declared in an extern "C" block with c_* types;
// c-note: <limits.h> is resolved by hand (INT_MAX is 2147483647 for
// c-note: the loop condition keeps i >= 0 first, exactly as C.
// c-note: &p[i] < &p[40] is pointer arithmetic on a local copy.
// c-note: __builtin_abort becomes abort.
// c-note: OFFSET folds to 32766 (65536/2 - 2 * sizeof(c_char)).
// c-note: MAP_ANON / MAP_FIXED fallbacks resolve on Linux glibc to
// c-note: MAP_ANONYMOUS (32) | MAP_FIXED (16) | MAP_PRIVATE (2), and
// c-note: O_RDONLY is 0, PROT_READ 1, PROT_WRITE 2; the #ifdef MAP_ANON
// c-note: body is kept; MAP_START 0x7fff8000 folds to 2147418112.
// c-note: Note the C guard also returns early when sizeof(ptr) differs
// c-note: from sizeof(i32) (true on LP64); that test is kept as written.
extern "C" {
    fn abort() -> void;
    fn open(path: ptr const c_char, flags: c_int) -> c_int;
    fn mmap(addr: ptr void, len: usize, prot: c_int, flags: c_int, fd: c_int, off: c_long) -> ptr void;
}
const int_max: i32 = 2147483647;
fn f(s: i32, p: ptr c_char) -> void {
    var pp: ptr c_char = p;
    var i: i32 = s;
    while (true) {
        if (!(i >= 0)) {
            break;
        }
        var lt: bool = false;
        unsafe {
            lt = pp + (i as usize) < pp + (40 as usize);
        }
        if (!lt) {
            break;
        }
        unsafe {
            pp[i] = -2 as c_char;
        }
        i += 1;
    }
}
fn main() -> i32 {
    var path: [10]c_char = ['/' as c_char, 'd' as c_char, 'e' as c_char, 'v' as c_char, '/' as c_char, 'z' as c_char, 'e' as c_char, 'r' as c_char, 'o' as c_char, 0];
    var fd: c_int = open((&path[0]) as ptr const c_char, 0);
    if (int_max != 2147483647 || sizeof(ptr c_char) != sizeof(i32)) {
        return 0;
    }
    var len_usize: usize = (65536 as i32) as usize;
    var pvoid: ptr void = null;
    var negp: ptr void = null;
    unsafe {
        pvoid = (2147418112 as usize) as ptr void;
        negp = ((0 as usize) - 1) as ptr void;
    }
    var mp: ptr void = mmap(pvoid, len_usize, 1 | 2, 32 | 16 | 2, fd, 0 as c_long);
    if (mp != negp) {
        var p: ptr c_char = null;
        unsafe {
            p = mp as ptr c_char;
            p = p + (32766 as i32) as usize;
            p[39] = 0 as c_char;
        }
        f(0, p);
        var v: c_char = 0;
        unsafe {
            v = p[39];
        }
        if (v != (-2 as c_char)) {
            abort();
        }
        unsafe {
            p[39] = 0 as c_char;
        }
        f(-1, p);
        unsafe {
            v = p[39];
        }
        if (v != (0 as c_char)) {
            abort();
        }
    }
    return 0;
}
