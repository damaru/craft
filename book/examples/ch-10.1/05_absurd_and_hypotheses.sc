fn head_or_zero(xs: []i32) -> i32 {
    if xs.len == 0 {
        return 0;
    }
    return xs[0];
}

law head_nonempty(xs: []i32, h: holds(xs.len != 0)) -> eq(i32, head_or_zero(xs), xs[0]) by proof;

comptime fn head_nonempty(xs: []i32, h: holds(xs.len != 0)) -> eq(i32, head_or_zero(xs), xs[0]) {
    if xs.len == 0 {
        return absurd(h);
    } else {
        return refl();
    }
}

fn main() -> i32 {
    const a: [3]i32 = [42, 1, 2];
    return head_or_zero(a[..]);
}