// source: refs/c-testsuite/tests/single-exec/00149.c
// tags: portable c99
// review: ok
// c-note: the compound literal &(struct S) { 1, 2 } is hoisted into the
// named global tmp, since a file-scope pointer needs an addressable object
struct S { a: i32, b: i32 }
var tmp: S = S { a: 1, b: 2 };
var s: ptr S = unsafe { (&tmp) as ptr S };
fn main() -> i32 { unsafe {
    if ((*s).a != 1) {
        return 1;
    }
    if ((*s).b != 2) {
        return 2;
    }
    return 0;
} }