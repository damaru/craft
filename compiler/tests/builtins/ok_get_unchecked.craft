// q: Q59
// §12.3 lists get_unchecked/get_unchecked_mut as unsafe operations, so the
// unchecked element accesses are written inside an unsafe block.
fn f() -> i32 {
    var a: [4]i32 = [0, 1, 2, 3];
    var b: [4]i32 = [0, 0, 0, 0];
    var x: i32 = 0;
    unsafe {
        x = *get_unchecked(&a, 1);
        const m: mut(i32) = get_unchecked_mut(^b, 1);
        *m = 3;
    }
    return x;
}
