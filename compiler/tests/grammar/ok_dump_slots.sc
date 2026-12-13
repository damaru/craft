// dump: ast
// q: SY-M8
struct S(T: type) { v: T }
fn S(T: type).get(self: ref(S(T))) -> T { return self.v; }
satisfy MyReq(S(u8)) {
    law refl(x: ref(S(u8))) -> true by proof;
}
fn main() -> i32 {
    unsafe { return 1; }
}
