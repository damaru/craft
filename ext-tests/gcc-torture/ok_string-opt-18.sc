// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/string-opt-18.c
// tags: portable c89 needs-libc
// c-note: mempcpy/memmove/memcmp/strcmp/strncmp are not in c99.sc,
// c-note: so they are declared in the extern "C" block with c99
// c-note: spellings. Pointer casts and the ptr + 8 comparison are
// c-note: inside unsafe in each test function and in main.
extern "C" {
    fn abort() -> void;
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
    fn mempcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
    fn memmove(d: ptr void, s: ptr const void, n: usize) -> ptr void;
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn strncmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int;
}
fn test1(ptr: ptr void) -> void {
    unsafe {
        if (memcpy(ptr, ptr, (8 as usize)) != ptr) {
            abort();
        }
    }
}
fn test2(ptr: ptr c_char) -> void {
    unsafe {
        if (mempcpy(ptr as ptr void, ptr as ptr const void, (8 as usize)) != ((ptr + 8) as ptr void)) {
            abort();
        }
    }
}
fn test3(ptr: ptr void) -> void {
    unsafe {
        if (memmove(ptr, ptr, (8 as usize)) != ptr) {
            abort();
        }
    }
}
fn test4(ptr: ptr c_char) -> void {
    unsafe {
        if (strcpy(ptr, ptr) != ptr) {
            abort();
        }
    }
}
fn test5(ptr: ptr void) -> void {
    unsafe {
        if (memcmp(ptr, ptr, (8 as usize)) != (0 as c_int)) {
            abort();
        }
    }
}
fn test6(ptr: ptr const c_char) -> void {
    if (strcmp(ptr, ptr) != (0 as c_int)) {
        abort();
    }
}
fn test7(ptr: ptr const c_char) -> void {
    if (strncmp(ptr, ptr, (8 as usize)) != (0 as c_int)) {
        abort();
    }
}
fn main() -> i32 {
    var buf: [10]c_char = [0, ..];
    var bp: ptr c_char = null;
    unsafe {
        bp = (&buf[0]) as ptr c_char;
        test1(bp as ptr void);
        test2(bp);
        test3(bp as ptr void);
        test4(bp);
        test5(bp as ptr void);
        test6(bp as ptr const c_char);
        test7(bp as ptr const c_char);
    }
    return 0;
}
