// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strspn-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the C file only includes lib/strspn.c; that included
// c-note: content is inlined here by hand and translated
// c-note: standalone (no main invented), as in the lib file.
// c-note: harness library file translated standalone (no main); the
// c-note: __noinline__ attribute is dropped and the __OPTIMIZE__ guard is
// c-note: kept as a runtime inside_main check (SafeC has no __OPTIMIZE__);
// c-note: inside_main is a var global read inside unsafe; pointer
// c-note: parameters are copied to locals (ptr parameter bindings are
// c-note: immutable, E003); dereferences and pointer arithmetic are in
// c-note: unsafe, and pointer subtraction casts both pointers to usize.
// c-note: the C file defines a function named strcspn (not strspn); that
// c-note: name and its first-char-not-in-set return are kept as written.
// c-note: the C goto proceed / break pair is rewritten with a found flag.
extern "C" {
    fn abort() -> void;
}
var inside_main: i32 = 0;
fn strcspn(s1: ptr const c_char, s2: ptr const c_char) -> usize {
    var p: ptr const c_char = s1;
    var inside: i32 = 0;
    unsafe {
        inside = inside_main;
    }
    if (inside != 0) {
        abort();
    }
    while (true) {
        var pc: c_char = 0;
        var found: bool = false;
        unsafe {
            pc = *p;
        }
        if (pc == (0 as c_char)) {
            break;
        }
        var q: ptr const c_char = s2;
        while (true) {
            var qc: c_char = 0;
            unsafe {
                qc = *q;
            }
            if (qc == (0 as c_char)) {
                break;
            }
            if (pc == qc) {
                found = true;
                break;
            }
            unsafe {
                q = q + 1;
            }
        }
        if (!found) {
            break;
        }
        unsafe {
            p = p + 1;
        }
    }
    var diff: usize = 0 as usize;
    unsafe {
        diff = (p as usize) - (s1 as usize);
    }
    return diff;
}
