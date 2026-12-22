// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20060609-1.c
// tags: portable c89 gcc-ext
// c-note: register becomes a plain local. The C while loop returns
// c-note: from inside its body and otherwise falls off the end; a
// c-note: final return of the same value is added.
fn __strspn_c2(__s: ptr const c_char, __accept1: i32, __accept2: i32) -> i32 {
    var __result: c_ulong = 0;
    unsafe {
        while (true) {
            var ch: i32 = __s[__result as usize] as i32;
            if (!((ch == __accept1) || (ch == __accept2))) {
                break;
            }
            return __result as i32;
        }
    }
    return __result as i32;
}
