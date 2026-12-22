// source: refs/tinycc/tests/tests2/25_quicksort.c
// tags: portable c89 needs-libc
// run: 62 83 4 89 36 21 74 37 65 33 96 38 53 16 74 55 
// run: 4 16 21 33 36 37 38 53 55 62 65 74 74 83 89 96 
// c-note: swap is renamed swap_fn (prelude name).
use io = cinclude("stdio.h");
var array: [16]i32 = [0, ..];
fn swap_fn(a: i32, b: i32) -> void {
    unsafe {
        var tmp: i32 = array[a];
        array[a] = array[b];
        array[b] = tmp;
    }
}
fn partition(left: i32, right: i32) -> i32 {
    var pivotIndex: i32 = left;
    var pivotValue: i32 = 0;
    var index: i32 = left;
    var i: i32 = 0;
    unsafe {
        pivotValue = array[pivotIndex];
    }
    swap_fn(pivotIndex, right);
    for (i = left; i < right; i += 1) {
        var ai: i32 = 0;
        unsafe {
            ai = array[i];
        }
        if (ai < pivotValue) {
            swap_fn(i, index);
            index += 1;
        }
    }
    swap_fn(right, index);
    return index;
}
fn quicksort(left: i32, right: i32) -> void {
    if (left >= right) {
        return;
    }
    var index: i32 = partition(left, right);
    quicksort(left, index - 1);
    quicksort(index + 1, right);
}
fn main() -> i32 {
    var i: i32 = 0;
    unsafe {
        array[0] = 62;
        array[1] = 83;
        array[2] = 4;
        array[3] = 89;
        array[4] = 36;
        array[5] = 21;
        array[6] = 74;
        array[7] = 37;
        array[8] = 65;
        array[9] = 33;
        array[10] = 96;
        array[11] = 38;
        array[12] = 53;
        array[13] = 16;
        array[14] = 74;
        array[15] = 55;
        for (i = 0; i < 16; i += 1) {
            io.printf("%d ", array[i]);
        }
    }
    io.printf("\n");
    quicksort(0, 15);
    var j: i32 = 0;
    unsafe {
        for (j = 0; j < 16; j += 1) {
            io.printf("%d ", array[j]);
        }
    }
    io.printf("\n");
    return 0;
}
