// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020819-1.c
// tags: portable c89 needs-libc
// c-note: K&R implicit-int declarations normalise to typed fns; foo() and
// c-note: implicit abort/exit are declared via stdlib.h; the int predicate
// c-note: foo() becomes foo() != 0 and k stores the bool as i32.
use libc = cinclude("stdlib.h");
fn foo() -> i32 {
    return 0;
}
fn main() -> i32 {
    var i: i32 = 0;
    var j: i32 = 0;
    var k: i32 = 0;
    var ccp_bad: i32 = 0;
    for (i = 0; i < 10; i += 1) {
        for (j = 0; j < 10; j += 1) {
            if (foo() != 0) {
                ccp_bad = 1;
            }
        }
        k = (ccp_bad != 0) as i32;
        if (k != 0) {
            libc.abort();
        }
    }
    libc.exit(0);
    return 0;
}
