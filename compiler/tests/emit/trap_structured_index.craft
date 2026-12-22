// q: Q160
// trap: index 2 out of range for length 2
fn pick(a: []i32, i: usize) -> i32 {
    return a[i];
}

fn main() -> i32 {
    var vals: [2]i32 = [7, 9];
    var i: usize = 0;
    var s: i32 = 0;
    while i < 4 {
        s = s + pick(vals[..], i);
        i = i + 1;
    }
    return s;
}
