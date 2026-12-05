fn apply_each(xs: []i32, f: ^((i32) -> void)) -> void {
    for x in xs {
        f(x);
    }
}

fn main() -> i32 {
    const nums: [4]i32 = [4]i32{1, 2, 3, 4};
    var sum: i32 = 0;
    const acc = (x: i32) use [^sum] -> void => {
        sum += x;
    };
    apply_each(nums[..], acc);
    return sum;
}