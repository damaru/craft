// mode: run
// exit: 61
// q: Q205
// A `const R: u64` or `const R: usize` parameter is usable as a range bound:
// `for k in 0..R` yields an index-width `k` comparable with `usize` locals,
// usable as an array index, and distinct instantiations materialize their own
// constant R (never the zero placeholder).
fn count_not(const R: u64, axis: usize) -> usize {
    var c: usize = 0;
    for k in 0..R {
        if k != axis {
            c += 1;
        }
    }
    return c;
}

fn sum_indices(const R: usize) -> usize {
    var s: usize = 0;
    var seen: [8]usize = [..];
    for k in 0..R {
        seen[k] = k + 1;
        s += seen[k];
    }
    return s;
}

fn main() -> i32 {
    return (count_not(5, 2) * 10 + sum_indices(6)) as i32;
}
