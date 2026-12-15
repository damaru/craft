fn is_sorted(xs: []i32) -> bool {
    if xs.len <= 1 { return true; }
    if xs[0] > xs[1] { return false; }
    return is_sorted(xs[1..]);
}

law sorted_short(xs: []i32, h: holds(xs.len <= 1)) -> holds(is_sorted(xs)) by proof;

comptime fn sorted_short(xs: []i32, h: holds(xs.len <= 1)) -> holds(is_sorted(xs)) {
    if xs.len <= 1 {
        return refl();
    } else {
        return absurd(h);
    }
}

fn main() -> i32 {
    const a: [1]i32 = [7];
    if is_sorted(a[..]) { return 0; }
    return 1;
}