// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr36034-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline attribute is dropped. The file-scope double
// c-note: arrays are var globals (a const aggregate with float
// c-note: elements is rejected) and are read and written inside
// c-note: unsafe blocks.
extern "C" {
    fn abort() -> void;
}
var x: [5][10]f64 = [[10.0, 11.0, 12.0, 13.0, 14.0, 15.0, -1.0, -1.0, -1.0, -1.0], [21.0, 22.0, 23.0, 24.0, 25.0, 26.0, -1.0, -1.0, -1.0, -1.0], [32.0, 33.0, 34.0, 35.0, 36.0, 37.0, -1.0, -1.0, -1.0, -1.0], [43.0, 44.0, 45.0, 46.0, 47.0, 48.0, -1.0, -1.0, -1.0, -1.0], [54.0, 55.0, 56.0, 57.0, 58.0, 59.0, -1.0, -1.0, -1.0, -1.0]];
var tmp: [5][6]f64 = [[0.0, ..], ..];
fn test_fn() -> void {
    for (var i: i32 = 0; i < 5; i += 1) {
        unsafe {
            tmp[i as usize][0 as usize] = x[i as usize][0 as usize];
            tmp[i as usize][1 as usize] = x[i as usize][1 as usize];
            tmp[i as usize][2 as usize] = x[i as usize][2 as usize];
            tmp[i as usize][3 as usize] = x[i as usize][3 as usize];
            tmp[i as usize][4 as usize] = x[i as usize][4 as usize];
            tmp[i as usize][5 as usize] = x[i as usize][5 as usize];
        }
    }
}
fn main() -> i32 {
    test_fn();
    for (var i: i32 = 0; i < 5; i += 1) {
        for (var j: i32 = 0; j < 6; j += 1) {
            var tv: f64 = 0.0;
            unsafe {
                tv = tmp[i as usize][j as usize];
            }
            if (tv == -1.0) {
                abort();
            }
        }
    }
    return 0;
}
