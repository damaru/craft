// flags: -I tests/lib -I compiler/tests/lib
// q: Q157 Q131
// Spec §11.4/errors.md §5: setjmp is allowed as an expression statement and as the
// whole controlling expression of `if` and `match` (literal arms plus default).
use sj = include(std/setjmp.sc);

fn as_if() -> i32 {
    var jb: sj.JmpBuf;
    if unsafe { sj.setjmp(^jb) } == 0 {
        return 1;
    }
    return 2;
}

fn as_match() -> i32 {
    var jb: sj.JmpBuf;
    match unsafe { sj.setjmp(^jb) } {
        0 => { return 1; }
        default => { return 2; }
    }
}

fn as_stmt() -> void {
    var jb: sj.JmpBuf;
    unsafe {
        sj.setjmp(^jb);
    }
}

fn main() -> i32 {
    return 0;
}
