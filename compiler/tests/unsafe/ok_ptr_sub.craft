// mode: run
// exit: 3
// q: Q34
// Pointer subtraction `p - q` on matching raw pointers yields `isize` inside `unsafe`.
fn diff(p: ptr i32, q: ptr i32) -> isize {
    unsafe { return p - q; }
}

fn main() -> i32 {
    var a: [4]i32 = [10, 20, 30, 40];
    unsafe {
        var p: ptr i32 = (&a[0]) as ptr i32;
        var q: ptr i32 = p + 3;
        return diff(q, p) as i32;
    }
}
