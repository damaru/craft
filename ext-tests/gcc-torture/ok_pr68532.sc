// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68532.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: SIZE macro becomes const; _Alignas(16) is dropped (only
// c-note: vectorisation was hinted, alignment is not observed);
// c-note: in is renamed in_arr and its parameter inp (in is reserved)
// c-note: and test is renamed test_fn (test is reserved).
extern "C" {
    fn abort() -> void;
}
const SIZE: i32 = 128;
var in_arr: [128]c_ushort = [0, ..];
fn test_fn(var sum: c_ushort, inp: ptr c_ushort, x: i32) -> i32 {
    unsafe {
        var j: i32 = 0;
        while (j < SIZE) {
            var prod: i32 = (inp[(j as usize)] as i32) * x;
            sum = ((sum as i32) + prod) as c_ushort;
            j += 8;
        }
        return (sum as i32);
    }
}
fn main() -> i32 {
    unsafe {
        var i1: i32 = 0;
        while (i1 < SIZE) {
            in_arr[(i1 as usize)] = i1 as c_ushort;
            i1 += 1;
        }
        if (test_fn(0, ((&in_arr[0]) as ptr c_ushort), 1) != 960) {
            abort();
        }
        return 0;
    }
}
