// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/ddd.c
// tags: portable c89
// c-note: file-scope var globals foo/bar are read inside unsafe.

var foo: i32 = 0;
var bar: i32 = 0;
fn main() -> i32 {
    var s: i32 = 0;
    unsafe {
        s = foo + bar;
    }
    return s;
}
