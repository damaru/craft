// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070121.c
// tags: portable c89
// c-note: the empty for body becomes a while loop; the C function
// c-note: is declared to return void* but falls off the end, so a
// c-note: return null is added.
struct node234_Tag {
    t1: i32,
    kids: [4]i32,
    elems: [3]ptr void
}
fn add234_internal(n: ptr node234_Tag, ei: i32) -> ptr void {
    var j: i32 = ei;
    unsafe {
        while ((j < 2) && ((*n).elems[(j + 1) as usize] != null)) {
            j += 1;
        }
        (*n).kids[(j + 1) as usize] = 0;
    }
    return null;
}
