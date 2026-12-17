// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920729-1.c
// tags: portable c89 gcc-ext
// c-note: the extern volatile int i becomes a defined file-scope var
// c-note: (volatile dropped); each read of it is inside unsafe, as is
// c-note: the infinite loop store. j is uninitialised in C, zeroed here.
var i: i32 = 0;
fn f() -> void {
    var j: i32 = 0;
    while (true) {
        unsafe {
            j = i;
        }
    }
}
