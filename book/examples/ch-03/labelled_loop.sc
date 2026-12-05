fn find_zero(grid: [3][3]i32) -> (usize, usize) {
    var row: usize = 0;
    var col: usize = 0;
    outer: for r in 0..3 {
        for c in 0..3 {
            if grid[r][c] == 0 {
                row = r;
                col = c;
                break outer;
            }
        }
    }
    return (row, col);
}

fn main() -> i32 {
    const g: [3][3]i32 = [3][3]i32{
        [3]i32{1, 2, 3},
        [3]i32{4, 0, 6},
        [3]i32{7, 8, 9},
    };
    const (r, c) = find_zero(g);
    return (r + c) as i32;
}