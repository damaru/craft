// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strstr-asm-lib.c
// tags: portable c89 needs-libc gcc-ext
// c-note: harness library file translated standalone (no main, no
// c-note: asm redirect of its own; that is in strstr-asm.c). The
// c-note: used attribute is dropped and the __OPTIMIZE__ guard is
// c-note: kept as a runtime inside_main check. The extern globals
// c-note: inside_main and p (defined by the harness test file)
// c-note: become var globals at 0/null, read inside unsafe.
// c-note: strlen/strchr/strcmp/strncmp are not all in c99.sc, so
// c-note: the missing ones are declared in the extern "C" block.
// c-note: The for loop over strchr results is sequenced with a
// c-note: local pointer; *s2 is read once inside unsafe.
extern "C" {
    fn abort() -> void;
    fn strlen(s: ptr const c_char) -> usize;
    fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn strncmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int;
}
const hello_arr: [12]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, ' ' as c_char, 'w' as c_char, 'o' as c_char, 'r' as c_char, 'l' as c_char, 'd' as c_char, 0];
var inside_main: i32 = 0;
var p_g: ptr const c_char = null;
fn my_strstr(s1: ptr const c_char, s2: ptr const c_char) -> ptr c_char {
    var len: usize = (0 as usize);
    var sp: ptr const c_char = s1;
    var first: c_char = 0;
    var inside: i32 = 0;
    var pg: ptr const c_char = null;
    unsafe {
        len = strlen(s2);
        first = *s2;
        inside = inside_main;
        pg = p_g;
    }
    if (inside != 0) {
        unsafe {
            if (s2 != pg || strcmp(s1, ((&hello_arr[0]) as ptr const c_char) + 2) != (0 as c_int)) {
                abort();
            }
        }
    }
    if (len == (0 as usize)) {
        var r0: ptr c_char = null;
        unsafe {
            r0 = s1 as ptr c_char;
        }
        return r0;
    }
    unsafe {
        sp = strchr(s1, first as c_int);
    }
    while (sp != null) {
        var found: bool = false;
        unsafe {
            if (strncmp(sp, s2, len) == (0 as c_int)) {
                found = true;
            }
        }
        if (found) {
            var r1: ptr c_char = null;
            unsafe {
                r1 = sp as ptr c_char;
            }
            return r1;
        }
        unsafe {
            sp = strchr(sp + 1, first as c_int);
        }
    }
    return null;
}
fn strstr(s1: ptr const c_char, s2: ptr const c_char) -> ptr c_char {
    var inside: i32 = 0;
    unsafe {
        inside = inside_main;
    }
    if (inside != 0) {
        abort();
    }
    return my_strstr(s1, s2);
}
