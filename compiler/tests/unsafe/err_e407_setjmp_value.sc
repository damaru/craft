// flags: -I tests/lib -I compiler/tests/lib
// expect: E407 line 9 col 40
// q: Q157
// errors.md §5: setjmp used as a value (bound to a local) is E407.
use sj = include(std/setjmp.sc);

fn bad_value() -> c_int {
    var jb: sj.JmpBuf;
    const v: c_int = unsafe { sj.setjmp(^jb) };
    return v;
}

fn main() -> i32 {
    return 0;
}
