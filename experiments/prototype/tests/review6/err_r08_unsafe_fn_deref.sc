// expect: dereference
// R6-08 (spec 12.2): a dereference in an unsafe fn body needs an unsafe { } block
unsafe fn f(p: ptr i32) -> i32 {
    return *p;
}

fn main() -> void {
}
