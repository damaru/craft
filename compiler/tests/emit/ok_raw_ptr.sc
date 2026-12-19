// q: Q78
// Lowering of `raw_ptr` on array, slice and str places (spec/language.md §13.1).
fn main() -> i32 {
    var a: [3]u8 = [11, 22, 33];
    var p: ptr u8 = raw_ptr(a);
    var s: []u8 = a[..];
    var ps: ptr u8 = raw_ptr(s);
    var t: str = "hi";
    var pt: ptr u8 = raw_ptr(t);
    unsafe {
        if *p != 11 { return 1; }
        if *ps != 11 { return 2; }
        if *pt != 104 { return 3; }
    }
    return 0;
}
