// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010525-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memcmp becomes a plain memcmp extern decl (3 bytes of
// c-note: "%_#", via a local c_char array); the parameter str is renamed
// c-note: strp (str is a SafeC type name); the missing return becomes 0;
// c-note: static is dropped.
extern "C" {
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
fn kind_varread(strp: ptr c_char) -> i32 {
    var lit: [4]c_char = ['%' as c_char, '_' as c_char, '#' as c_char, 0];
    var lp: ptr const void = null;
    var sp: ptr const void = null;
    unsafe {
        lp = (&lit[0]) as ptr const void;
        sp = strp as ptr const void;
    }
    if (memcmp(lp, sp, 3) == (0 as c_int)) {
        return 2;
    }
    return 0;
}