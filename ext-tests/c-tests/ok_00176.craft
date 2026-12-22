// source: refs/c-testsuite/tests/single-exec/00176.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 62 83 4 89 36 21 74 37 65 33 96 38 53 16 74 55 
// run: 4 16 21 33 36 37 38 53 55 62 65 74 74 83 89 96 
// c-note: the C function swap shadows the prelude name swap (E209), so it
// is named swap_idx; the quicksort logic is otherwise unchanged
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
var array: [16]i32 = [0, ..];
fn swap_idx(a: i32, b: i32) -> void { unsafe {
    var tmp: i32 = array[a];
    array[a] = array[b];
    array[b] = tmp;
} }
fn partition(left: i32, right: i32) -> i32 { unsafe {
    var pivotIndex: i32 = left;
    var pivotValue: i32 = array[pivotIndex];
    var index: i32 = left;
    var i: i32 = 0;
    swap_idx(pivotIndex, right);
    for (i = left; i < right; i += 1) {
        if (array[i] < pivotValue) {
            swap_idx(i, index);
            index += 1;
        }
    }
    swap_idx(right, index);
    return index;
} }
fn quicksort(left: i32, right: i32) -> void {
    if (left >= right) {
        return;
    }
    var index: i32 = partition(left, right);
    quicksort(left, index - 1);
    quicksort(index + 1, right);
}
fn main() -> i32 { unsafe {
    var i: i32 = 0;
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
        var r1: c_int = printf("%d ", array[i]);
    }
    var r2: c_int = printf("\n");
    quicksort(0, 15);
    for (i = 0; i < 16; i += 1) {
        var r3: c_int = printf("%d ", array[i]);
    }
    var r4: c_int = printf("\n");
    return 0;
} }