// expect: E300 line 8
// q: Q154
// The bound function's signature must equal the operation's after the
// satisfaction's arguments are substituted; a different result is E300.
requirement Show(T: type) { fn show(x: ref(T)) -> i32; }
struct A { x: i32 }
fn a_show(x: ref(A)) -> u8 { return 1; }
satisfy Show(A) { const show = a_show; }
