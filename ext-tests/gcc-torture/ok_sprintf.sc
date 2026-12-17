// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/sprintf.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: builtins harness test translated standalone (main_test as a
// c-note: plain fn, no main invented). The static buffer is a var
// c-note: global accessed inside unsafe; literal memcmp sources become
// c-note: const c_char arrays passed as ptr const void.
extern "C" {
    fn abort() -> void;
    fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_int;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
const efoo: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0];
const ebar: [4]c_char = ['b' as c_char, 'a' as c_char, 'r' as c_char, 0];
const ebarf: [5]c_char = ['b' as c_char, 'a' as c_char, 'r' as c_char, 'f' as c_char, 0];
var buffer: [32]c_char = [0, ..];
fn test1() -> void {
    unsafe {
        sprintf((&buffer[0]) as ptr c_char, "foo");
    }
}
fn test2() -> c_int {
    var r: c_int = 0;
    unsafe {
        r = sprintf((&buffer[0]) as ptr c_char, "foo");
    }
    return r;
}
fn test3() -> void {
    unsafe {
        sprintf((&buffer[0]) as ptr c_char, "%s", "bar");
    }
}
fn test4() -> c_int {
    var r: c_int = 0;
    unsafe {
        r = sprintf((&buffer[0]) as ptr c_char, "%s", "bar");
    }
    return r;
}
fn test5(ptr: ptr c_char) -> void {
    unsafe {
        sprintf((&buffer[0]) as ptr c_char, "%s", ptr);
    }
}
fn main_test() -> void {
    unsafe {
        memset((&buffer[0]) as ptr void, 'A' as c_int, 32 as usize);
    }
    test1();
    unsafe {
        if (memcmp((&buffer[0]) as ptr const void, (&efoo[0]) as ptr const void, 4 as usize) != 0 || buffer[4] != ('A' as c_char)) {
            abort();
        }
    }
    unsafe {
        memset((&buffer[0]) as ptr void, 'A' as c_int, 32 as usize);
    }
    if (test2() != (3 as c_int)) {
        abort();
    }
    unsafe {
        if (memcmp((&buffer[0]) as ptr const void, (&efoo[0]) as ptr const void, 4 as usize) != 0 || buffer[4] != ('A' as c_char)) {
            abort();
        }
    }
    unsafe {
        memset((&buffer[0]) as ptr void, 'A' as c_int, 32 as usize);
    }
    test3();
    unsafe {
        if (memcmp((&buffer[0]) as ptr const void, (&ebar[0]) as ptr const void, 4 as usize) != 0 || buffer[4] != ('A' as c_char)) {
            abort();
        }
    }
    unsafe {
        memset((&buffer[0]) as ptr void, 'A' as c_int, 32 as usize);
    }
    if (test4() != (3 as c_int)) {
        abort();
    }
    unsafe {
        if (memcmp((&buffer[0]) as ptr const void, (&ebar[0]) as ptr const void, 4 as usize) != 0 || buffer[4] != ('A' as c_char)) {
            abort();
        }
    }
    unsafe {
        memset((&buffer[0]) as ptr void, 'A' as c_int, 32 as usize);
        test5((&ebarf[0]) as ptr c_char);
        if (memcmp((&buffer[0]) as ptr const void, (&ebarf[0]) as ptr const void, 5 as usize) != 0 || buffer[5] != ('A' as c_char)) {
            abort();
        }
    }
}
