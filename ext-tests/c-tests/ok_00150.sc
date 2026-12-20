// source: refs/c-testsuite/tests/single-exec/00150.c
// tags: portable c99
// review: ok
// c-note: the compound literals are hoisted into the named globals tmp and
// gs1; {.b = 2, .a = 1} names its fields, {[0] = 1, 1+1} is the array
// [1, 2]; s->ps1->a is written through an intermediate ps1
struct S1 { a: i32, b: i32 }
struct S2 { s1: S1, ps1: ptr S1, arr: [2]i32 }
var gs1: S1 = S1 { a: 1, b: 2 };
var tmp: S2 = unsafe { S2 { s1: S1 { b: 2, a: 1 }, ps1: (&gs1) as ptr S1, arr: [1, 2] } };
var s: ptr S2 = unsafe { (&tmp) as ptr S2 };
fn main() -> i32 { unsafe {
    var ps1: ptr S1 = (*s).ps1;
    if ((*s).s1.a != 1) {
        return 1;
    }
    if ((*s).s1.b != 2) {
        return 2;
    }
    if ((*ps1).a != 1) {
        return 3;
    }
    if ((*ps1).b != 2) {
        return 4;
    }
    if ((*s).arr[0] != 1) {
        return 5;
    }
    if ((*s).arr[1] != 2) {
        return 6;
    }
    return 0;
} }