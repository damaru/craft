// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG17.c
// tags: portable c89
// c-note: the file-scope double d is a var global, read inside
// c-note: unsafe (E401). main falls off the end in C; return 0
// c-note: added.
var d: f64 = 0.0;
fn main() -> i32 {
    var i: i32 = 0;
    unsafe {
        i = d as i32;
    }
    return 0;
}
