// q: Q156
// expect: E505 line 9
// The prerequisite Q(T) of the imported R must be checked: Q(W) is not
// satisfied here.
include("lib.sc");

struct W { x: i32 }
fn wf(a: ref(W)) -> bool { return a.x < 0; }
satisfy R(W) { const f = wf; }
fn main() -> i32 { return 0; }
