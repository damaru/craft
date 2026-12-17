// q: Q192 Q207
// A Drop satisfaction with a may_dangle mask crosses the .sci boundary.
include("lib.sc");
struct Holder { a: Audit(i32) }
fn main() -> i32 {
    var h: Holder = Holder { a: Audit { val: 1 } };
    return h.a.val - 1;
}
