// An item-level `when` that is not taken contributes no function, no struct
// and no name resolution at all; the taken one contributes `C`.
when (false) {
    fn f() -> i32 { return nope; }
    struct S { a: Missing }
}
when (true) {
    const C: i32 = 7;
}
const D: i32 = C + 1;
fn main() -> i32 { return D; }
