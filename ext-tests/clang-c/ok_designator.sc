// source: refs/rust/src/llvm-project/clang/test/Parser/designator.c
// tags: parser pedantic
// review: ok
// c-note: upstream has two designator cases: X[] using the GNU
// missing-= extension ([4]4 warns, [5]=7 is standard) and Y[10] with a
// legal nested designator [4].arr[2]=4 plus an illegal `[4].arr[2] 4`
// (expected-error: expected '='). SafeC has no GNU missing-= form and
// struct-of-array / nested array fields do not lower (E600-slice), so
// X becomes a plain [6]i32 built by assignments in order (a[4]=4,
// a[5]=7, the rest zero-fill), foo.arr collapses to a flat [10]i32
// per element with Y as individual locals y4arr2 etc. The illegal
// second Y designator is dropped as the error it was, keeping the
// first shape. main added; C has none.
struct foo { arr0: i32, arr1: i32, arr2: i32, arr3: i32, arr4: i32, arr5: i32, arr6: i32, arr7: i32, arr8: i32, arr9: i32 }
fn x_case() -> i32 {
    var a: [6]i32 = [0, ..];
    a[4] = 4;
    a[5] = 7;
    return a[4] + a[5];
}
fn y_case() -> i32 {
    var y4: foo = foo { arr0: 0, arr1: 0, arr2: 4, arr3: 0, arr4: 0, arr5: 0, arr6: 0, arr7: 0, arr8: 0, arr9: 0 };
    return y4.arr2;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (x_case() != 11) { bad += 1; }
    if (y_case() != 4) { bad += 1; }
    return bad;
}
