// source: refs/c-testsuite/tests/single-exec/00185.c
// tags: portable c89 needs-libc needs-cpp
// review: ok
// run: 0: 12
// run: 1: 34
// run: 2: 56
// run: 3: 78
// run: 4: 90
// run: 5: 123
// run: 6: 456
// run: 7: 789
// run: 8: 8642
// run: 9: 9753
// run: 0: 12
// run: 1: 34
// run: 2: 56
// run: 3: 78
// run: 4: 90
// run: 5: 123
// run: 6: 456
// run: 7: 789
// run: 8: 8642
// run: 9: 9753
// c-note: the two identical arrays keep their C names; the trailing comma
// of Array2's initializer is dropped; Count++ is Count += 1
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var Count: i32 = 0;
    var Array: [10]i32 = [12, 34, 56, 78, 90, 123, 456, 789, 8642, 9753];
    for (Count = 0; Count < 10; Count += 1) {
        var r1: c_int = printf("%d: %d\n", Count, Array[Count]);
    }
    var Array2: [10]i32 = [12, 34, 56, 78, 90, 123, 456, 789, 8642, 9753];
    for (Count = 0; Count < 10; Count += 1) {
        var r2: c_int = printf("%d: %d\n", Count, Array2[Count]);
    }
    return 0;
} }
