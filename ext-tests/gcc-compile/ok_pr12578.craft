// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr12578.c
// tags: portable c89
// c-note: while (--len) and the post-increments *s++ are sequenced
// c-note: explicitly (decrement/test, read-then-step) inside unsafe;
// c-note: switch becomes match with numeric char codes.
fn trivial_regexp_p(var s: ptr i32, var len: i32) -> void {
    while (true) {
        len -= 1;
        if (len == 0) {
            break;
        }
        var ch: i32 = 0;
        unsafe {
            ch = *s;
            s = s + 1;
        }
        match (ch) {
            92 => {
                var ch2: i32 = 0;
                unsafe {
                    ch2 = *s;
                    s = s + 1;
                }
                match (ch2) {
                    124 => { }
                    default => { }
                }
            }
            default => { }
        }
    }
}
