// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030725-1.c
// tags: portable c89
// c-note: the file-scope globals are var globals; their reads
// c-note: and the pointer arithmetic are inside unsafe.
var x: i32 = 0;
var y: ptr i32 = null;
var z: i32 = 0;
var p: ptr i32 = null;
fn foo() -> void {
    var c1: i32 = 0;
    unsafe {
        c1 = ((x == 1) || (x == 3)) as i32;
    }
    var off: i32 = 0;
    unsafe {
        off = 8 * c1 + z;
        p = y + (off as usize);
    }
}
