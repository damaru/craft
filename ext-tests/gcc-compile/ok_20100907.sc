// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20100907.c
// tags: portable c89
// c-note: the file-scope array a is renamed a_arr (a struct tag and a
// c-note: variable share one namespace in SafeC). Reads of the const
// c-note: array and writes of the var globals b and c are in unsafe.
struct a {
    a: i32,
    b: i32
}
const a_arr: [1]a = [a { a: 1, b: 2 }];
var b: a = a { a: 0, b: 0 };
var c: a = a { a: 0, b: 0 };
fn t() -> void {
    var idx: i32 = 0;
    unsafe {
        b = a_arr[idx as usize];
        c = a_arr[idx as usize];
    }
}
