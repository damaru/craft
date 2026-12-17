// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010605-1.c
// tags: portable c99 gcc-ext
// c-note: the local size is 10, concretising the VLA struct field
// c-note: val[size] to [10]c_char and lifting the struct to item level;
// c-note: the nested function is lifted to item level; main's unused
// c-note: argc/argv parameters are dropped.
struct block {
    val: [10]c_char,
}
fn retframe_block() -> block {
    var p: ptr block = null;
    unsafe {
        return *p;
    }
}
fn main() -> i32 {
    return 0;
}