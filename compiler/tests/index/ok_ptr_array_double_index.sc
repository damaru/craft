// q: Q100
fn f(best_paths: ptr [250]c_char, p2d: ptr [10][250]c_char, n: i32) -> ptr c_char {
    unsafe {
        var c: c_char = best_paths[n as usize][0];
        var d: c_char = (*p2d)[n as usize][0];
        if (c == d) {
            return (&(*p2d)[n as usize][0]) as ptr c_char;
        }
        return (&best_paths[n as usize][0]) as ptr c_char;
    }
}
